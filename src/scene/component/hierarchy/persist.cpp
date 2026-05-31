#include "scene/component/hierarchy/persist.hpp"

#include "core/result.hpp"
#include "scene/component/hierarchy/component.hpp"
#include "scene/component/identity/component.hpp"
#include "scene/world.hpp"

#include <memory>
#include <string>
#include <string_view>

#include "io/json.hpp"
#include "persist/scene/detail/entity_guid_json.hpp"
#include "persist/scene/scene_component_codec.hpp"
#include "persist/scene/scene_component_codec_registry.hpp"

namespace delta::grfx::scene {
    namespace {
        class HierarchySceneCodec final : public persist::scene::SceneComponentCodec {
          public:
            [[nodiscard]] std::string_view componentId() const noexcept override {
                return "scene.hierarchy";
            }

            [[nodiscard]] bool hasComponent(World const &world, EntityId entity) const override {
                return world.hasComponent<HierarchyComponent>(entity);
            }

            [[nodiscard]] core::Result<io::json::Value> writeJson(
                World const                       &world,
                EntityId                           entity,
                persist::scene::SceneWriteContext &context
            ) const override {
                (void) context;
                HierarchyComponent const &hierarchy = world.component<HierarchyComponent>(entity);
                io::json::Value           result    = io::json::Value::object();
                if (!hierarchy.parent.has_value()) {
                    return result;
                }

                EntityId const parent = *hierarchy.parent;
                if (!world.isAlive(parent) || !world.hasComponent<IdentityComponent>(parent)) {
                    return core::fail(core::ErrorCode::InvalidArgument, "Scene hierarchy parent is not alive.");
                }

                result["parent"] =
                    persist::scene::entityGuidString(world.component<IdentityComponent>(parent).guid);
                return result;
            }

            [[nodiscard]] core::Status readJsonAndApply(
                World                            &world,
                EntityId                          entity,
                io::json::Value const            &json,
                persist::scene::SceneReadContext &context
            ) const override {
                if (!json.is_object()) {
                    return core::fail(core::ErrorCode::ParseError, std::string{context.path()} + " must be an object.");
                }

                io::json::JsonObjectView view{json, std::string{context.path()}};
                io::json::Value const   *parent_json = view.optionalField("parent");
                if (parent_json == nullptr) {
                    return {};
                }

                EntityGuid         parent_guid;
                core::Status const status = persist::scene::readEntityGuid(*parent_json, view.fieldPath("parent"), parent_guid);
                if (!core::ok(status)) {
                    return status;
                }
                context.addPendingParent(world.component<IdentityComponent>(entity).guid, parent_guid);
                return {};
            }
        };

    } // namespace

    core::Status registerHierarchyScenePersistCodec(
        persist::scene::SceneComponentCodecRegistry &registry
    ) {
        return registry.add(std::make_unique<HierarchySceneCodec>());
    }

} // namespace delta::grfx::scene
