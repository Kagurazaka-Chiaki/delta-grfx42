#ifndef DELTA_GRFX_MATH_VECTOR_VEC3_OPS_HPP
#define DELTA_GRFX_MATH_VECTOR_VEC3_OPS_HPP

#include "math/vector/vec3.hpp"

namespace delta::grfx::math {

    template<ArithmeticScalarLike T>
    [[nodiscard]] constexpr Vec<T, 3> cross(Vec<T, 3> lhs, Vec<T, 3> rhs) noexcept {
        return {
            lhs.y * rhs.z - lhs.z * rhs.y,
            lhs.z * rhs.x - lhs.x * rhs.z,
            lhs.x * rhs.y - lhs.y * rhs.x,
        };
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_VECTOR_VEC3_OPS_HPP
