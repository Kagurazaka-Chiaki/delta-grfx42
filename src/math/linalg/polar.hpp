#ifndef DELTA_GRFX_MATH_LINALG_POLAR_HPP
#define DELTA_GRFX_MATH_LINALG_POLAR_HPP

#include "math/linalg/svd.hpp"
#include "math/matrix.hpp"
#include "math/scalar/scalar.hpp"

#include <cstddef>

namespace delta::grfx::math {

    template<FloatingScalarLike T, std::size_t Dimension>
    struct PolarDecomposition {
        Mat<T, Dimension, Dimension> orthogonal = Mat<T, Dimension, Dimension>::identity();
        Mat<T, Dimension, Dimension> symmetric  = Mat<T, Dimension, Dimension>::zero();
    };

    template<FloatingScalarLike T>
    using Polar2x2 = PolarDecomposition<T, 2>;

    template<FloatingScalarLike T>
    using Polar3x3 = PolarDecomposition<T, 3>;

    template<FloatingScalarLike T>
    using Polar4x4 = PolarDecomposition<T, 4>;

    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] PolarDecomposition<T, Dimension> rightPolarDecomposition(
        Mat<T, Dimension, Dimension> value,
        T                            epsilon = kEpsilonV<T>
    ) noexcept {
        Svd<T, Dimension> const            decomposition = svd(value, epsilon);
        Mat<T, Dimension, Dimension> const right_vectors = transpose(decomposition.v_t);

        return PolarDecomposition<T, Dimension>{
            .orthogonal = decomposition.u * decomposition.v_t,
            .symmetric  = right_vectors * diagonal(decomposition.singular_values) * decomposition.v_t,
        };
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] PolarDecomposition<T, Dimension> polarDecomposition(
        Mat<T, Dimension, Dimension> value,
        T                            epsilon = kEpsilonV<T>
    ) noexcept {
        return rightPolarDecomposition(value, epsilon);
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_LINALG_POLAR_HPP
