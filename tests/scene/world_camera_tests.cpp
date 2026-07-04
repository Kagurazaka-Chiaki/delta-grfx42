
#include "camera/camera.hpp"
#include "math/matrix.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"
#include "scene/entity.hpp"
#include "scene/entity_preset.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <cmath>

#include "feature/builtin.hpp"
#include "feature/camera/world_camera.hpp"
#include "feature/directional_light/component.hpp"
#include "feature/skybox/component.hpp"

namespace delta::grfx::scene {

    namespace {

        [[nodiscard]] SceneComponentRegistry const &sceneRegistry() noexcept {
            return feature::builtinFeatureCatalog().sceneComponentRegistry();
        }

        TEST_CASE("camera feature creates default camera from world space") {
            math::Scalar const    sqrt2 = std::sqrt(math::Scalar{2});
            math::Scalar const    sqrt3 = std::sqrt(math::Scalar{3});
            math::Vec3 const      eye{math::Scalar{1}, sqrt2, sqrt3};
            World                 world{};
            scene::EntityId const camera_entity = scene::ensureMainCamera(world);
            camera::Camera const  camera        = scene::camera(world, camera_entity);

            math::Vec3 const camera_forward   = camera.cameraToWorld().transformVector(math::Vec3{0.0F, 0.0F, -1.0F});
            math::Vec3 const expected_forward = math::normalized(math::Vec3{-math::Scalar{1}, -sqrt2, -sqrt3});

            CHECK(camera.cameraToWorld() != camera::Camera{}.cameraToWorld());
            CHECK(camera.position() == eye);
            CHECK(math::isNearlyEqual(camera_forward, expected_forward));
        }

        TEST_CASE("World spawns camera and can promote it to main camera") {
            World          world{};
            camera::Camera camera{};
            camera.setPosition(math::Vec3{5.0F, 6.0F, 7.0F});

            EntityId const entity = scene::spawnCamera(
                world,
                scene::CameraDesc{
                    .name             = "Gameplay Camera",
                    .camera           = camera,
                    .make_main_camera = true,
                }
            );

            CHECK(entity.isValid());
            CHECK(scene::findMainCameraEntity(world) == entity);
            CHECK(scene::hasCamera(world, entity));
            CHECK(scene::camera(world, entity).position() == math::Vec3{5.0F, 6.0F, 7.0F});
        }

        TEST_CASE("World rejects non-camera entity as main camera") {
            World          world{};
            EntityId const entity = world.spawn(
                sceneRegistry(),
                entityPreset("StaticMesh").build()
            );

            CHECK_FALSE(scene::setMainCamera(world, entity));
            CHECK(scene::findMainCameraEntity(world) != entity);
        }

        TEST_CASE("World exposes camera through main camera entity id") {
            World world{};
            (void) scene::ensureMainCamera(world);
            EntityId const camera_entity = scene::findMainCameraEntity(world);
            camera::Camera camera        = scene::camera(world, camera_entity);

            camera::Projection projection = camera.projection();
            camera::setAspectRatio(projection, 16.0F / 9.0F);
            camera::setNearPlane(projection, 0.01F);
            camera.setProjection(projection);
            scene::setCamera(world, camera_entity, camera);

            CHECK(camera::aspectRatio(scene::camera(world, camera_entity).projection()) == 16.0F / 9.0F);
            CHECK(camera::nearPlane(scene::camera(world, camera_entity).projection()) == 0.01F);
        }

        TEST_CASE("World can replace camera component data") {
            World world{};
            (void) scene::ensureMainCamera(world);
            EntityId const camera_entity = scene::findMainCameraEntity(world);
            camera::Camera camera{};

            camera::Projection projection = camera.projection();
            camera::setAspectRatio(projection, 4.0F / 3.0F);
            camera::setFarPlane(projection, 500.0F);
            camera.setProjection(projection);
            scene::setCamera(world, camera_entity, camera);

            CHECK(camera::aspectRatio(scene::camera(world, camera_entity).projection()) == 4.0F / 3.0F);
            CHECK(camera::farPlane(scene::camera(world, camera_entity).projection()) == 500.0F);
        }

        TEST_CASE("World reset clears directional light components and feature-owned camera") {
            World world{};
            (void) scene::ensureMainCamera(world);
            EntityId const entity = world.createEntity("Sun");
            world.setComponent(entity, scene::DirectionalLightComponent{});
            world.setComponent(entity, scene::SkyboxComponent{});

            CHECK(world.hasComponent<delta::grfx::scene::DirectionalLightComponent>(entity));
            CHECK(world.hasComponent<delta::grfx::scene::SkyboxComponent>(entity));

            world.reset();

            CHECK(world.entities().empty());
            CHECK_FALSE(scene::findMainCameraEntity(world).isValid());
        }

        TEST_CASE("World can destroy feature-owned main camera entity") {
            World world{};
            (void) scene::ensureMainCamera(world);

            EntityId const camera_entity = scene::findMainCameraEntity(world);
            CHECK(camera_entity.isValid());
            CHECK(world.isAlive(camera_entity));
            CHECK(scene::hasCamera(world, camera_entity));
            CHECK(world.destroyEntity(camera_entity));
            CHECK_FALSE(world.isAlive(camera_entity));
            CHECK_FALSE(scene::findMainCameraEntity(world).isValid());
        }

    } // namespace

} // namespace delta::grfx::scene
