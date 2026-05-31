#ifndef DELTA_GRFX_MATH_VECTOR_HPP
#define DELTA_GRFX_MATH_VECTOR_HPP

#include "core/types.hpp"         // IWYU pragma: export
#include "math/scalar/scalar.hpp" // IWYU pragma: export
#include "math/vector/vec.hpp"    // IWYU pragma: export
#include "math/vector/vec2.hpp"   // IWYU pragma: export
#include "math/vector/vec3.hpp"   // IWYU pragma: export
#include "math/vector/vec4.hpp"   // IWYU pragma: export

namespace delta::grfx::math {

    using Vec2 = Vec<Scalar, 2>;
    using Vec3 = Vec<Scalar, 3>;
    using Vec4 = Vec<Scalar, 4>;

    using Vec2f = Vec<core::f32, 2>;
    using Vec3f = Vec<core::f32, 3>;
    using Vec4f = Vec<core::f32, 4>;

    using Vec2d = Vec<core::f64, 2>;
    using Vec3d = Vec<core::f64, 3>;
    using Vec4d = Vec<core::f64, 4>;

    using Vec2i = Vec<core::i32, 2>;
    using Vec3i = Vec<core::i32, 3>;
    using Vec4i = Vec<core::i32, 4>;

} // namespace delta::grfx::math

#include "math/vector/vec3_ops.hpp" // IWYU pragma: export
#include "math/vector/vec_ops.hpp"  // IWYU pragma: export

#endif // DELTA_GRFX_MATH_VECTOR_HPP
