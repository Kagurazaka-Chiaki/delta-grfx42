#include "camera/projection_edit.hpp"

#include "math/scalar.hpp"

#include <algorithm>
#include <variant>

namespace delta::grfx::camera {
    namespace {

        constexpr math::Scalar kMinimumNearPlane        = 0.001F;
        constexpr math::Scalar kMinimumPlaneInterval    = 0.001F;
        constexpr math::Scalar kMinimumPerspectiveFov   = math::radians(1.0F);
        constexpr math::Scalar kMaximumPerspectiveFov   = math::radians(179.0F);
        constexpr math::Scalar kMinimumOrthographicSize = 0.01F;

        void clampProjectionPlanes(Projection &projection) noexcept {
            std::visit(
                [](auto &value) noexcept {
                    value.far_plane  = std::max(value.far_plane, kMinimumNearPlane + kMinimumPlaneInterval);
                    value.near_plane = std::clamp(
                        value.near_plane,
                        kMinimumNearPlane,
                        value.far_plane - kMinimumPlaneInterval
                    );
                    value.far_plane = std::max(value.far_plane, value.near_plane + kMinimumPlaneInterval);
                },
                projection
            );
        }

    } // namespace

    ProjectionMode projectionMode(Projection const &projection) noexcept {
        if (std::holds_alternative<PerspectiveProjection>(projection)) {
            return ProjectionMode::Perspective;
        }
        return ProjectionMode::Orthographic;
    }

    bool setProjectionMode(Projection &projection, ProjectionMode mode) noexcept {
        Projection const before = projection;
        if (projectionMode(projection) == mode) {
            return false;
        }

        math::Scalar const aspect_ratio = aspectRatio(projection);
        math::Scalar const near_plane   = nearPlane(projection);
        math::Scalar const far_plane    = farPlane(projection);
        if (mode == ProjectionMode::Perspective) {
            projection = PerspectiveProjection{
                .vertical_fov_y = PerspectiveProjection{}.vertical_fov_y,
                .aspect_ratio   = aspect_ratio,
                .near_plane     = near_plane,
                .far_plane      = far_plane,
            };
        } else {
            projection = OrthographicProjection{
                .vertical_size = OrthographicProjection{}.vertical_size,
                .aspect_ratio  = aspect_ratio,
                .near_plane    = near_plane,
                .far_plane     = far_plane,
            };
        }

        return before != projection;
    }

    std::optional<math::Scalar> perspectiveFov(Projection const &projection) noexcept {
        auto const *perspective = std::get_if<PerspectiveProjection>(&projection);
        if (perspective == nullptr) {
            return std::nullopt;
        }
        return perspective->vertical_fov_y;
    }

    bool setPerspectiveFov(Projection &projection, math::Scalar vertical_fov_y) noexcept {
        auto *perspective = std::get_if<PerspectiveProjection>(&projection);
        if (perspective == nullptr) {
            return false;
        }

        math::Scalar const before = perspective->vertical_fov_y;
        perspective->vertical_fov_y =
            std::clamp(vertical_fov_y, kMinimumPerspectiveFov, kMaximumPerspectiveFov);
        return before != perspective->vertical_fov_y;
    }

    std::optional<math::Scalar> orthographicSize(Projection const &projection) noexcept {
        auto const *orthographic = std::get_if<OrthographicProjection>(&projection);
        if (orthographic == nullptr) {
            return std::nullopt;
        }
        return orthographic->vertical_size;
    }

    bool setOrthographicSize(Projection &projection, math::Scalar vertical_size) noexcept {
        auto *orthographic = std::get_if<OrthographicProjection>(&projection);
        if (orthographic == nullptr) {
            return false;
        }

        math::Scalar const before   = orthographic->vertical_size;
        orthographic->vertical_size = std::max(vertical_size, kMinimumOrthographicSize);
        return before != orthographic->vertical_size;
    }

    bool setNearPlaneClamped(Projection &projection, math::Scalar near_plane) noexcept {
        math::Scalar const before = nearPlane(projection);
        setNearPlane(projection, near_plane);
        clampProjectionPlanes(projection);
        return before != nearPlane(projection);
    }

    bool setFarPlaneClamped(Projection &projection, math::Scalar far_plane) noexcept {
        math::Scalar const before = farPlane(projection);
        setFarPlane(projection, far_plane);
        clampProjectionPlanes(projection);
        return before != farPlane(projection);
    }

} // namespace delta::grfx::camera
