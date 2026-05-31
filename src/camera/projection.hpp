#ifndef DELTA_GRFX_CAMERA_PROJECTION_HPP
#define DELTA_GRFX_CAMERA_PROJECTION_HPP

#include "math/scalar.hpp"

#include <type_traits>
#include <variant>

namespace delta::grfx::camera {

    struct PerspectiveProjection {
        math::Scalar vertical_fov_y = math::kHalfPi;
        math::Scalar aspect_ratio   = 1.0F;
        math::Scalar near_plane     = 0.1F;
        math::Scalar far_plane      = 1000.0F;

        [[nodiscard]] bool operator==(PerspectiveProjection const &) const noexcept = default;
    };

    struct OrthographicProjection {
        math::Scalar vertical_size = 2.0F;
        math::Scalar aspect_ratio  = 1.0F;
        math::Scalar near_plane    = 0.1F;
        math::Scalar far_plane     = 1000.0F;

        [[nodiscard]] bool operator==(OrthographicProjection const &) const noexcept = default;
    };

    using Projection = std::variant<PerspectiveProjection, OrthographicProjection>;

    [[nodiscard]] inline math::Scalar aspectRatio(Projection const &projection) noexcept {
        return std::visit([](auto const &value) noexcept { return value.aspect_ratio; }, projection);
    }

    inline void setAspectRatio(Projection &projection, math::Scalar aspect_ratio) noexcept {
        std::visit([aspect_ratio](auto &value) noexcept { value.aspect_ratio = aspect_ratio; }, projection);
    }

    [[nodiscard]] inline math::Scalar nearPlane(Projection const &projection) noexcept {
        return std::visit([](auto const &value) noexcept { return value.near_plane; }, projection);
    }

    inline void setNearPlane(Projection &projection, math::Scalar near_plane) noexcept {
        std::visit([near_plane](auto &value) noexcept { value.near_plane = near_plane; }, projection);
    }

    [[nodiscard]] inline math::Scalar farPlane(Projection const &projection) noexcept {
        return std::visit([](auto const &value) noexcept { return value.far_plane; }, projection);
    }

    inline void setFarPlane(Projection &projection, math::Scalar far_plane) noexcept {
        std::visit([far_plane](auto &value) noexcept { value.far_plane = far_plane; }, projection);
    }

    [[nodiscard]] inline bool projectionsNearlyEqual(
        PerspectiveProjection const &lhs,
        PerspectiveProjection const &rhs
    ) noexcept {
        return math::isNearlyEqual(lhs.vertical_fov_y, rhs.vertical_fov_y) &&
               math::isNearlyEqual(lhs.aspect_ratio, rhs.aspect_ratio) &&
               math::isNearlyEqual(lhs.near_plane, rhs.near_plane) && math::isNearlyEqual(lhs.far_plane, rhs.far_plane);
    }

    [[nodiscard]] inline bool projectionsNearlyEqual(
        OrthographicProjection const &lhs,
        OrthographicProjection const &rhs
    ) noexcept {
        return math::isNearlyEqual(lhs.vertical_size, rhs.vertical_size) &&
               math::isNearlyEqual(lhs.aspect_ratio, rhs.aspect_ratio) &&
               math::isNearlyEqual(lhs.near_plane, rhs.near_plane) && math::isNearlyEqual(lhs.far_plane, rhs.far_plane);
    }

    [[nodiscard]] inline bool projectionsNearlyEqual(Projection const &lhs, Projection const &rhs) noexcept {
        if (lhs.index() != rhs.index()) {
            return false;
        }

        return std::visit(
            [](auto const &lhs_value, auto const &rhs_value) noexcept {
                using LhsT = std::decay_t<decltype(lhs_value)>;
                using RhsT = std::decay_t<decltype(rhs_value)>;
                if constexpr (std::is_same_v<LhsT, RhsT>) {
                    return projectionsNearlyEqual(lhs_value, rhs_value);
                } else {
                    return false;
                }
            },
            lhs,
            rhs
        );
    }

} // namespace delta::grfx::camera

#endif // DELTA_GRFX_CAMERA_PROJECTION_HPP
