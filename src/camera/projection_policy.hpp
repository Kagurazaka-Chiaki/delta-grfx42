#ifndef DELTA_GRFX_CAMERA_PROJECTION_POLICY_HPP
#define DELTA_GRFX_CAMERA_PROJECTION_POLICY_HPP

#include "camera/projection.hpp"
#include "math/scalar.hpp"

#include <optional>

namespace delta::grfx::camera {

    enum class ProjectionMode {
        Perspective,
        Orthographic,
    };

    class ProjectionPolicyView {
      public:
        explicit ProjectionPolicyView(Projection const &projection) noexcept;

        [[nodiscard]] auto mode() const noexcept -> ProjectionMode;
        [[nodiscard]] auto perspectiveVerticalFovY() const noexcept -> std::optional<math::Scalar>;
        [[nodiscard]] auto orthographicVerticalSize() const noexcept -> std::optional<math::Scalar>;

      private:
        Projection const &projection_;
    };

    class ProjectionPolicy {
      public:
        explicit ProjectionPolicy(Projection &projection) noexcept;

        [[nodiscard]] auto mode() const noexcept -> ProjectionMode;
        [[nodiscard]] auto perspectiveVerticalFovY() const noexcept -> std::optional<math::Scalar>;
        [[nodiscard]] auto orthographicVerticalSize() const noexcept -> std::optional<math::Scalar>;

        auto switchMode(ProjectionMode mode) noexcept -> bool;
        auto setPerspectiveVerticalFovYClamped(math::Scalar vertical_fov_y) noexcept -> bool;
        auto setOrthographicVerticalSizeClamped(math::Scalar vertical_size) noexcept -> bool;
        auto setNearPlaneClamped(math::Scalar near_plane) noexcept -> bool;
        auto setFarPlaneClamped(math::Scalar far_plane) noexcept -> bool;

      private:
        Projection &projection_;
    };

} // namespace delta::grfx::camera

#endif // DELTA_GRFX_CAMERA_PROJECTION_POLICY_HPP
