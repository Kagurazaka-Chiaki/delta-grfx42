#ifndef DELTA_GRFX_MATH_LINALG_SVD_TYPES_HPP
#define DELTA_GRFX_MATH_LINALG_SVD_TYPES_HPP

#include "math/matrix.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"

#include <cstddef>

namespace delta::grfx::math {

    template<FloatingScalarLike T, std::size_t Dimension>
    struct Svd {
        Mat<T, Dimension, Dimension> u = Mat<T, Dimension, Dimension>::identity();
        Vec<T, Dimension>            singular_values{};
        Mat<T, Dimension, Dimension> v_t = Mat<T, Dimension, Dimension>::identity();
    };

    template<FloatingScalarLike T>
    using Svd2x2 = Svd<T, 2>;

    template<FloatingScalarLike T>
    using Svd3x3 = Svd<T, 3>;

    template<FloatingScalarLike T>
    using Svd4x4 = Svd<T, 4>;

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_LINALG_SVD_TYPES_HPP
