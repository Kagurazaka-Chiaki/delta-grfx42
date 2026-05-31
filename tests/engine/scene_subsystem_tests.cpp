#include "engine/subsystem/asset_subsystem.hpp"
#include "engine/subsystem/scene_subsystem.hpp"
#include "scene/entity.hpp"

#include <doctest/doctest.h>

#include "feature/camera/world_camera.hpp"
#include "feature/static_mesh/component.hpp"

namespace delta::grfx {
    namespace {

        TEST_CASE("SceneSubsystem initializes world without demo scene content") {
            AssetSubsystem asset;
            SceneSubsystem scene;

            scene.startup(asset);

            CHECK(scene.world().entities().size() == 1U);
            CHECK(scene::hasCamera(scene.world(), scene::findMainCameraEntity(scene.world())));
            for (scene::EntityId const entity: scene.world().entities()) {
                CHECK_FALSE(scene.world().hasComponent<delta::grfx::scene::StaticMeshComponent>(entity));
            }
        }

    } // namespace
} // namespace delta::grfx
