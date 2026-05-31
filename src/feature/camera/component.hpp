#ifndef DELTA_GRFX_FEATURE_CAMERA_COMPONENT_HPP
#define DELTA_GRFX_FEATURE_CAMERA_COMPONENT_HPP

#include "camera/camera.hpp"
#include "camera/projection.hpp"
#include "camera/reflection.hpp" // IWYU pragma: keep
#include "core/reflection.hpp"
#include "scene/component/transform/component.hpp"

namespace delta::grfx::scene {

    struct CameraComponent {
        grfx::camera::Projection projection{grfx::camera::PerspectiveProjection{}};

        [[nodiscard]] bool operator==(CameraComponent const &) const noexcept = default;
    };

    struct MainCameraComponent {
        [[nodiscard]] bool operator==(MainCameraComponent const &) const noexcept = default;
    };

    [[nodiscard]] inline scene::TransformComponent transformComponentFromCamera(
        grfx::camera::Camera const &camera
    ) noexcept {
        return {
            .translation = camera.position(),
            .rotation    = camera.orientation(),
            .scale       = {1.0F, 1.0F, 1.0F},
        };
    }

    [[nodiscard]] inline CameraComponent cameraComponentFromCamera(grfx::camera::Camera const &camera) noexcept {
        return {
            .projection = camera.projection(),
        };
    }

    [[nodiscard]] inline grfx::camera::Camera cameraFromComponents(
        scene::TransformComponent const &transform,
        CameraComponent const           &component
    ) noexcept {
        grfx::camera::Camera camera{};
        camera.setCameraToWorld(transform.rigidLocalToWorld());
        camera.setProjection(component.projection);
        return camera;
    }

} // namespace delta::grfx::scene

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::scene::CameraComponent> {
    static constexpr std::string_view kName = "delta.grfx.scene.CameraComponent";

    static inline auto const kFields =
        fieldList(memberField<&delta::grfx::scene::CameraComponent::projection>("projection"));
};

#endif // DELTA_GRFX_FEATURE_CAMERA_COMPONENT_HPP
