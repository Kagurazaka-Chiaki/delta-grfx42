#ifndef DELTA_GRFX_CAMERA_CAMERA_HPP
#define DELTA_GRFX_CAMERA_CAMERA_HPP

#include "camera/projection.hpp"
#include "camera/view.hpp"
#include "geometry/geometry.hpp"
#include "math/lie.hpp"
#include "math/scalar.hpp"
#include "math/vector.hpp"

#include <variant>

namespace delta::grfx::camera {

    class Camera {
      public:
        constexpr Camera() noexcept = default;

        [[nodiscard]] constexpr CameraView const &view() const noexcept {
            return view_;
        }

        constexpr void setView(CameraView view) noexcept {
            view_ = view;
        }

        [[nodiscard]] constexpr math::SE3 cameraToWorld() const noexcept {
            return view_.camera_to_world;
        }

        constexpr void setCameraToWorld(math::SE3 camera_to_world) noexcept {
            view_.camera_to_world = camera_to_world;
        }

        [[nodiscard]] constexpr math::Vec3 position() const noexcept {
            return view_.camera_to_world.translation();
        }

        constexpr void setPosition(math::Vec3 position) noexcept {
            view_.camera_to_world = math::SE3::fromRotationTranslation(orientation(), position);
        }

        [[nodiscard]] constexpr math::SO3 orientation() const noexcept {
            return view_.camera_to_world.rotation();
        }

        constexpr void setOrientation(math::SO3 orientation) noexcept {
            view_.camera_to_world = math::SE3::fromRotationTranslation(orientation, position());
        }

        [[nodiscard]] math::SE3 worldToCamera() const noexcept {
            return cameraToWorld().inverse();
        }

        [[nodiscard]] Projection const &projection() const noexcept {
            return projection_;
        }

        void setProjection(Projection projection) noexcept {
            projection_ = projection;
        }

        [[nodiscard]] PerspectiveProjection const *perspectiveProjection() const noexcept {
            return std::get_if<PerspectiveProjection>(&projection_);
        }

        [[nodiscard]] OrthographicProjection const *orthographicProjection() const noexcept {
            return std::get_if<OrthographicProjection>(&projection_);
        }

        [[nodiscard]] geometry::Frustum frustum() const noexcept {
            return std::visit(
                [this](auto const &projection) noexcept -> geometry::Frustum {
                    return frustumFromProjection(projection);
                },
                projection_
            );
        }

        [[nodiscard]] math::Scalar verticalFovY() const noexcept {
            if (auto const *perspective = perspectiveProjection()) {
                return perspective->vertical_fov_y;
            }
            return PerspectiveProjection{}.vertical_fov_y;
        }

        void setVerticalFovY(math::Scalar vertical_fov_y) noexcept {
            auto projection           = perspectiveProjectionValue();
            projection.vertical_fov_y = vertical_fov_y;
            projection_               = projection;
        }

        [[nodiscard]] math::Scalar aspectRatio() const noexcept {
            return camera::aspectRatio(projection_);
        }

        void setAspectRatio(math::Scalar aspect_ratio) noexcept {
            camera::setAspectRatio(projection_, aspect_ratio);
        }

        [[nodiscard]] math::Scalar nearPlane() const noexcept {
            return camera::nearPlane(projection_);
        }

        void setNearPlane(math::Scalar near_plane) noexcept {
            camera::setNearPlane(projection_, near_plane);
        }

        [[nodiscard]] math::Scalar farPlane() const noexcept {
            return camera::farPlane(projection_);
        }

        void setFarPlane(math::Scalar far_plane) noexcept {
            camera::setFarPlane(projection_, far_plane);
        }

      private:
        [[nodiscard]] geometry::Frustum frustumFromProjection(PerspectiveProjection const &projection) const noexcept {
            return geometry::Frustum::fromPerspective({
                cameraToWorld(),
                projection.vertical_fov_y,
                projection.aspect_ratio,
                projection.near_plane,
                projection.far_plane,
            });
        }

        [[nodiscard]] geometry::Frustum frustumFromProjection(OrthographicProjection const &projection) const noexcept {
            return geometry::Frustum::fromOrthographic({
                cameraToWorld(),
                projection.vertical_size,
                projection.aspect_ratio,
                projection.near_plane,
                projection.far_plane,
            });
        }

        [[nodiscard]] PerspectiveProjection perspectiveProjectionValue() const noexcept {
            if (auto const *perspective = perspectiveProjection()) {
                return *perspective;
            }

            return {
                .vertical_fov_y = PerspectiveProjection{}.vertical_fov_y,
                .aspect_ratio   = aspectRatio(),
                .near_plane     = nearPlane(),
                .far_plane      = farPlane(),
            };
        }

        CameraView view_{};
        Projection projection_{PerspectiveProjection{}};
    };

} // namespace delta::grfx::camera

#endif // DELTA_GRFX_CAMERA_CAMERA_HPP
