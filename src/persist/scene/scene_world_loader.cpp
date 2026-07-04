#include "persist/scene/scene_world_loader.hpp"

#include "core/result.hpp"
#include "scene/entity.hpp"
#include "scene/hierarchy.hpp"
#include "scene/world.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "io/json.hpp"
#include "persist/scene/detail/entity_guid_json.hpp"
#include "persist/scene/scene_component_codec_registry.hpp"

namespace delta::grfx::persist::scene {
    namespace {

        using Json = io::json::Value;

        [[nodiscard]] Json const *findField(Json const &object, std::string_view name) {
            if (!object.is_object()) {
                return nullptr;
            }
            auto const found = object.find(std::string{name});
            if (found == object.end()) {
                return nullptr;
            }
            return &*found;
        }

        [[nodiscard]] core::Status readIdentityComponent(
            Json const       &component,
            SceneEntityAsset &entity,
            std::string_view  context
        ) {
            if (!component.is_object()) {
                return core::fail(core::ErrorCode::ParseError, std::string{context} + " must be an object.");
            }

            io::json::JsonObjectView view{component, std::string{context}};
            Json const              *guid_json = findField(component, "guid");
            if (guid_json != nullptr && !guid_json->is_null()) {
                grfx::scene::EntityGuid guid;
                core::Status const      status = readEntityGuid(*guid_json, view.fieldPath("guid"), guid);
                if (!core::ok(status)) {
                    return status;
                }
                if (guid != entity.guid) {
                    return core::fail(
                        core::ErrorCode::ParseError,
                        std::string{context} + ".guid conflicts with entity guid."
                    );
                }
            }

            core::Status status = view.optionalString("name", entity.name);
            if (!core::ok(status)) {
                return status;
            }
            return view.optionalString("stable_path", entity.stable_path);
        }

        [[nodiscard]] core::Result<std::vector<SceneEntityAsset>> normalizeEntitiesForLoad(
            std::vector<SceneEntityAsset> const &entities,
            SceneComponentCodecRegistry const   &registry
        ) {
            std::vector<SceneEntityAsset>                                     normalized = entities;
            std::unordered_map<grfx::scene::EntityGuid, bool, EntityGuidHash> seen_guids;

            for (SceneEntityAsset &entity: normalized) {
                if (!entity.guid.isValid()) {
                    return core::fail(core::ErrorCode::ParseError, "Scene entity guid is invalid.");
                }
                if (seen_guids.contains(entity.guid)) {
                    return core::fail(core::ErrorCode::ParseError, "Scene entity guid is duplicated.");
                }
                seen_guids[entity.guid] = true;

                for (SceneComponentAsset const &component: entity.components) {
                    if (component.component_id == "scene.identity") {
                        core::Status const status = readIdentityComponent(
                            component.data,
                            entity,
                            "entity.components.scene.identity"
                        );
                        if (!core::ok(status)) {
                            return core::fail(status.error());
                        }
                        continue;
                    }
                    if (registry.find(component.component_id) == nullptr) {
                        return core::fail(
                            core::ErrorCode::UnsupportedFormat,
                            "Unknown scene component: " + component.component_id
                        );
                    }
                }
            }

            return normalized;
        }

        [[nodiscard]] core::Status applyPendingParents(
            grfx::scene::World &world,
            SceneReadContext   &context
        ) {
            for (PendingParentLink const &link: context.pendingParentLinks()) {
                std::optional<grfx::scene::EntityId> const child  = context.entityFromGuid(link.child);
                std::optional<grfx::scene::EntityId> const parent = context.entityFromGuid(link.parent);
                if (!child.has_value() || !parent.has_value()) {
                    return core::fail(core::ErrorCode::InvalidArgument, "Scene hierarchy asset contains a dangling parent.");
                }

                grfx::scene::ValidationStatus status =
                    grfx::scene::setParent(world, *child, *parent, grfx::scene::ReparentMode::KeepLocal);
                if (!core::ok(status)) {
                    return core::fail(core::ErrorCode::InvalidArgument, status.error().message);
                }
            }
            return {};
        }

    } // namespace

    core::Status applySceneAssetToWorld(
        grfx::scene::World                &world,
        SceneAsset const                  &asset,
        SceneComponentCodecRegistry const &registry
    ) {
        core::Result<std::vector<SceneEntityAsset>> normalized =
            normalizeEntitiesForLoad(asset.entities, registry);
        if (!core::ok(normalized)) {
            return core::fail(normalized.error());
        }

        grfx::scene::World temp_world;
        temp_world.setSettings(asset.settings);
        SceneReadContext context;

        for (SceneEntityAsset const &entity: *normalized) {
            grfx::scene::IdentityComponent identity{
                .guid        = entity.guid,
                .name        = entity.name,
                .stable_path = entity.stable_path,
            };
            grfx::scene::EntityId const created = temp_world.createEntity(identity);
            context.bindEntity(entity.guid, created);
        }

        for (SceneEntityAsset const &entity: *normalized) {
            std::optional<grfx::scene::EntityId> const target = context.entityFromGuid(entity.guid);
            if (!target.has_value()) {
                return core::fail(core::ErrorCode::InvalidArgument, "Scene entity guid was not created.");
            }

            for (SceneComponentAsset const &component: entity.components) {
                if (component.component_id == "scene.identity") {
                    continue;
                }

                SceneComponentCodec const *codec = registry.find(component.component_id);
                if (codec == nullptr) {
                    return core::fail(
                        core::ErrorCode::UnsupportedFormat,
                        "Unknown scene component: " + component.component_id
                    );
                }

                context.setPath("entity.components." + component.component_id);
                core::Status const status = codec->readJsonAndApply(temp_world, *target, component.data, context);
                if (!core::ok(status)) {
                    return status;
                }
            }
        }

        core::Status const hierarchy_status = applyPendingParents(temp_world, context);
        if (!core::ok(hierarchy_status)) {
            return hierarchy_status;
        }

        world = std::move(temp_world);
        return {};
    }

} // namespace delta::grfx::persist::scene
