#include "feature/camera/world_camera.hpp"

#include "camera/view.hpp"
#include "math/axis.hpp"
#include "math/vector.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/world.hpp"

#include <cmath>
#include <utility>

#include "coordinate/space.hpp"
#include "feature/camera/component.hpp"

namespace delta::grfx::scene {
    namespace {

        [[nodiscard]] constexpr math::Vec3 worldUp() noexcept {
            return coordinate::axisDirectionVector(coordinate::DefaultWorldSpace::kUpAxis);
        }

    } // namespace

    math::SE3 defaultCameraToWorld() noexcept {
        math::Vec3 const eye{
            1.0F,
            std::sqrt(2.0F),
            std::sqrt(3.0F),
        };
        return grfx::camera::cameraToWorldFromLookAt(eye, math::Vec3{}, worldUp());
    }

    scene::EntityId spawnCamera(scene::World &world, CameraDesc desc) {
        scene::EntityId const entity = world.createEntity(std::move(desc.name));
        setCamera(world, entity, desc.camera);
        if (desc.make_main_camera) {
            (void) setMainCamera(world, entity);
        }
        return entity;
    }

    bool hasCamera(scene::World const &world, scene::EntityId entity) noexcept {
        return world.hasComponent<scene::TransformComponent>(entity) && world.hasComponent<CameraComponent>(entity);
    }

    grfx::camera::Camera camera(scene::World const &world, scene::EntityId entity) noexcept {
        assert(hasCamera(world, entity));
        return cameraFromComponents(world.component<scene::TransformComponent>(entity), world.component<CameraComponent>(entity));
    }

    void setCamera(scene::World &world, scene::EntityId entity, grfx::camera::Camera const &camera) {
        assert(world.isAlive(entity));
        world.setComponent(entity, transformComponentFromCamera(camera));
        world.setComponent(entity, cameraComponentFromCamera(camera));
    }

    scene::EntityId findMainCameraEntity(scene::World const &world) noexcept {
        for (scene::EntityId const entity: world.entities()) {
            if (world.hasComponent<MainCameraComponent>(entity) && hasCamera(world, entity)) {
                return entity;
            }
        }
        return {};
    }

    scene::EntityId ensureMainCamera(scene::World &world) {
        scene::EntityId const existing = findMainCameraEntity(world);
        if (existing.isValid()) {
            return existing;
        }

        grfx::camera::Camera camera{};
        camera.setCameraToWorld(defaultCameraToWorld());
        return spawnCamera(world, CameraDesc{
                                      .name             = "Camera",
                                      .camera           = camera,
                                      .make_main_camera = true,
                                  });
    }

    bool setMainCamera(scene::World &world, scene::EntityId entity) noexcept {
        if (!hasCamera(world, entity)) {
            return false;
        }

        for (scene::EntityId const existing: world.entities()) {
            (void) world.removeComponent<MainCameraComponent>(existing);
        }
        world.setComponent(entity, MainCameraComponent{});
        return true;
    }

} // namespace delta::grfx::scene
