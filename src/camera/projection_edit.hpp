#ifndef DELTA_GRFX_CAMERA_PROJECTION_EDIT_HPP
#define DELTA_GRFX_CAMERA_PROJECTION_EDIT_HPP

#include "camera/projection.hpp"
#include "math/scalar.hpp"

#include <optional>

namespace delta::grfx::camera {

    enum class ProjectionMode {
        Perspective,
        Orthographic,
    };

    [[nodiscard]] ProjectionMode projectionMode(Projection const &projection) noexcept;
    [[nodiscard]] bool           setProjectionMode(Projection &projection, ProjectionMode mode) noexcept;

    [[nodiscard]] std::optional<math::Scalar> perspectiveFov(Projection const &projection) noexcept;
    [[nodiscard]] bool                        setPerspectiveFov(Projection &projection, math::Scalar vertical_fov_y) noexcept;

    [[nodiscard]] std::optional<math::Scalar> orthographicSize(Projection const &projection) noexcept;
    [[nodiscard]] bool                        setOrthographicSize(Projection &projection, math::Scalar vertical_size) noexcept;

    [[nodiscard]] bool setNearPlaneClamped(Projection &projection, math::Scalar near_plane) noexcept;
    [[nodiscard]] bool setFarPlaneClamped(Projection &projection, math::Scalar far_plane) noexcept;

} // namespace delta::grfx::camera

#endif // DELTA_GRFX_CAMERA_PROJECTION_EDIT_HPP
