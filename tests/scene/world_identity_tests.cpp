
#include "scene/component/identity/component.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include "feature/camera/world_camera.hpp"

namespace delta::grfx::scene {

    namespace {

        TEST_CASE("World assigns identity to created entities") {
            World world{};

            EntityId const first  = world.createEntity("Sun");
            EntityId const second = world.createEntity("CameraRig");

            CHECK(world.hasComponent<delta::grfx::scene::IdentityComponent>(first));
            CHECK(world.hasComponent<delta::grfx::scene::IdentityComponent>(second));
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(first).guid.isValid());
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(second).guid.isValid());
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(first).guid != world.component<delta::grfx::scene::IdentityComponent>(second).guid);
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(first).name == "Sun");
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(second).name == "CameraRig");
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(first).stable_path.empty());
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(second).stable_path.empty());
        }

        TEST_CASE("World assigns new identity when reusing entity slot") {
            World world{};

            EntityId const   entity      = world.createEntity("Old");
            EntityGuid const before_guid = world.component<delta::grfx::scene::IdentityComponent>(entity).guid;

            CHECK(world.destroyEntity(entity));

            EntityId const reused = world.createEntity("New");
            CHECK(reused.index == entity.index);
            CHECK(reused.generation != entity.generation);
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(reused).guid.isValid());
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(reused).guid != before_guid);
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(reused).name == "New");
        }

        TEST_CASE("World main camera has identity") {
            World world{};
            (void) scene::ensureMainCamera(world);

            EntityId const camera_entity = scene::findMainCameraEntity(world);

            CHECK(world.hasComponent<delta::grfx::scene::IdentityComponent>(camera_entity));
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(camera_entity).guid.isValid());
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(camera_entity).name == "Camera");
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(camera_entity).stable_path.empty());
        }

        TEST_CASE("World preserves explicit identity component on create") {
            World world{};
        }

    } // namespace

} // namespace delta::grfx::scene
