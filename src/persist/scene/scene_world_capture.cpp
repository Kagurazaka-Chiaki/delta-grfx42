#include "persist/scene/scene_world_capture.hpp"

#include "core/result.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <string>

#include "io/json.hpp"
#include "persist/scene/scene_component_codec_registry.hpp"

namespace delta::grfx::persist::scene {
    namespace {

        using Json = io::json::Value;

        [[nodiscard]] core::Result<SceneEntityAsset> captureEntity(
            grfx::scene::World const          &world,
            grfx::scene::EntityId              entity,
            SceneComponentCodecRegistry const &registry
        ) {
            if (!world.hasComponent<grfx::scene::IdentityComponent>(entity)) {
                return core::fail(core::ErrorCode::InvalidArgument, "Scene entity is missing identity.");
            }

            grfx::scene::IdentityComponent const &identity =
                world.component<grfx::scene::IdentityComponent>(entity);
            if (!identity.guid.isValid()) {
                return core::fail(core::ErrorCode::InvalidArgument, "Scene entity identity guid is invalid.");
            }

            SceneEntityAsset result{
                .guid        = identity.guid,
                .name        = identity.name,
                .stable_path = identity.stable_path,
                .components  = {},
            };

            SceneWriteContext context;
            for (auto const &codec: registry.codecs()) {
                if (!codec->hasComponent(world, entity)) {
                    continue;
                }

                context.setPath("entity.components." + std::string{codec->componentId()});
                core::Result<Json> component_json = codec->writeJson(world, entity, context);
                if (!core::ok(component_json)) {
                    return core::fail(component_json.error());
                }
                result.components.push_back(SceneComponentAsset{
                    .component_id = std::string{codec->componentId()},
                    .data         = *component_json,
                });
            }

            return result;
        }

    } // namespace

    core::Result<SceneAsset> captureSceneAssetFromWorld(
        grfx::scene::World const          &world,
        SceneComponentCodecRegistry const &registry
    ) {
        SceneAsset result;
        result.settings = world.settings();
        for (grfx::scene::EntityId const entity: world.entities()) {
            core::Result<SceneEntityAsset> serialized = captureEntity(world, entity, registry);
            if (!core::ok(serialized)) {
                return core::fail(serialized.error());
            }
            result.entities.push_back(*serialized);
        }
        return result;
    }

} // namespace delta::grfx::persist::scene
