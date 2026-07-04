#ifndef DELTA_GRFX_FEATURE_CAMERA_WORLD_CAMERA_HPP
#define DELTA_GRFX_FEATURE_CAMERA_WORLD_CAMERA_HPP

#include "camera/camera.hpp"
#include "math/lie.hpp"
#include "scene/entity.hpp"

#include <string>

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::scene {

    struct CameraDesc {
        std::string          name = "Camera";
        grfx::camera::Camera camera{};
        bool                 make_main_camera = false;
    };

    [[nodiscard]] math::SE3            defaultCameraToWorld(math::Vec3 world_up) noexcept;
    [[nodiscard]] math::SE3            defaultCameraToWorld(scene::World const &world) noexcept;
    [[nodiscard]] scene::EntityId      spawnCamera(scene::World &world, CameraDesc desc);
    [[nodiscard]] bool                 hasCamera(scene::World const &world, scene::EntityId entity) noexcept;
    [[nodiscard]] grfx::camera::Camera camera(scene::World const &world, scene::EntityId entity) noexcept;
    void                               setCamera(scene::World &world, scene::EntityId entity, grfx::camera::Camera const &camera);
    [[nodiscard]] scene::EntityId      findMainCameraEntity(scene::World const &world) noexcept;
    [[nodiscard]] scene::EntityId      ensureMainCamera(scene::World &world);
    [[nodiscard]] bool                 setMainCamera(scene::World &world, scene::EntityId entity) noexcept;

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_FEATURE_CAMERA_WORLD_CAMERA_HPP
