#include "camera/projection_policy.hpp"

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

    ProjectionPolicyView::ProjectionPolicyView(Projection const &projection) noexcept
        : projection_(projection) {
    }

    auto ProjectionPolicyView::mode() const noexcept -> ProjectionMode {
        if (std::holds_alternative<PerspectiveProjection>(projection_)) {
            return ProjectionMode::Perspective;
        }
        return ProjectionMode::Orthographic;
    }

    auto ProjectionPolicyView::perspectiveVerticalFovY() const noexcept -> std::optional<math::Scalar> {
        auto const *perspective = std::get_if<PerspectiveProjection>(&projection_);
        if (perspective == nullptr) {
            return std::nullopt;
        }
        return perspective->vertical_fov_y;
    }

    auto ProjectionPolicyView::orthographicVerticalSize() const noexcept -> std::optional<math::Scalar> {
        auto const *orthographic = std::get_if<OrthographicProjection>(&projection_);
        if (orthographic == nullptr) {
            return std::nullopt;
        }
        return orthographic->vertical_size;
    }

    ProjectionPolicy::ProjectionPolicy(Projection &projection) noexcept
        : projection_(projection) {
    }

    auto ProjectionPolicy::mode() const noexcept -> ProjectionMode {
        return ProjectionPolicyView{projection_}.mode();
    }

    auto ProjectionPolicy::perspectiveVerticalFovY() const noexcept -> std::optional<math::Scalar> {
        return ProjectionPolicyView{projection_}.perspectiveVerticalFovY();
    }

    auto ProjectionPolicy::orthographicVerticalSize() const noexcept -> std::optional<math::Scalar> {
        return ProjectionPolicyView{projection_}.orthographicVerticalSize();
    }

    auto ProjectionPolicy::switchMode(ProjectionMode mode) noexcept -> bool {
        Projection const before = projection_;
        if (ProjectionPolicyView{projection_}.mode() == mode) {
            return false;
        }

        math::Scalar const aspect_ratio = aspectRatio(projection_);
        math::Scalar const near_plane   = nearPlane(projection_);
        math::Scalar const far_plane    = farPlane(projection_);
        if (mode == ProjectionMode::Perspective) {
            projection_ = PerspectiveProjection{
                .vertical_fov_y = PerspectiveProjection{}.vertical_fov_y,
                .aspect_ratio   = aspect_ratio,
                .near_plane     = near_plane,
                .far_plane      = far_plane,
            };
        } else {
            projection_ = OrthographicProjection{
                .vertical_size = OrthographicProjection{}.vertical_size,
                .aspect_ratio  = aspect_ratio,
                .near_plane    = near_plane,
                .far_plane     = far_plane,
            };
        }

        return before != projection_;
    }

    auto ProjectionPolicy::setPerspectiveVerticalFovYClamped(math::Scalar vertical_fov_y) noexcept -> bool {
        auto *perspective = std::get_if<PerspectiveProjection>(&projection_);
        if (perspective == nullptr) {
            return false;
        }

        math::Scalar const before = perspective->vertical_fov_y;
        perspective->vertical_fov_y =
            std::clamp(vertical_fov_y, kMinimumPerspectiveFov, kMaximumPerspectiveFov);
        return before != perspective->vertical_fov_y;
    }

    auto ProjectionPolicy::setOrthographicVerticalSizeClamped(math::Scalar vertical_size) noexcept -> bool {
        auto *orthographic = std::get_if<OrthographicProjection>(&projection_);
        if (orthographic == nullptr) {
            return false;
        }

        math::Scalar const before   = orthographic->vertical_size;
        orthographic->vertical_size = std::max(vertical_size, kMinimumOrthographicSize);
        return before != orthographic->vertical_size;
    }

    auto ProjectionPolicy::setNearPlaneClamped(math::Scalar near_plane) noexcept -> bool {
        math::Scalar const before = nearPlane(projection_);
        setNearPlane(projection_, near_plane);
        clampProjectionPlanes(projection_);
        return before != nearPlane(projection_);
    }

    auto ProjectionPolicy::setFarPlaneClamped(math::Scalar far_plane) noexcept -> bool {
        math::Scalar const before = farPlane(projection_);
        setFarPlane(projection_, far_plane);
        clampProjectionPlanes(projection_);
        return before != farPlane(projection_);
    }

} // namespace delta::grfx::camera
