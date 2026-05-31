#ifndef DELTA_GRFX_GEOMETRY_PLANE_HPP
#define DELTA_GRFX_GEOMETRY_PLANE_HPP

#include "math/scalar/scalar.hpp"
#include "math/vector/vec3.hpp"

namespace delta::grfx::geometry {

    struct Plane3 {
        math::Vec<math::Scalar, 3> normal{};
        math::Scalar               distance = 0.0F;

        [[nodiscard]] constexpr bool operator==(Plane3 const &) const noexcept = default;
    };

} // namespace delta::grfx::geometry

#endif // DELTA_GRFX_GEOMETRY_PLANE_HPP
