#ifndef DELTA_GRFX_MATH_LINALG_SVD_OPS_HPP
#define DELTA_GRFX_MATH_LINALG_SVD_OPS_HPP

#include "math/linalg/svd/types.hpp"
#include "math/matrix.hpp"
#include "math/scalar/scalar.hpp"

#include <cstddef>

namespace delta::grfx::math {

    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] Mat<T, Dimension, Dimension> singularValueMatrix(Svd<T, Dimension> const &decomposition) noexcept {
        return diagonal(decomposition.singular_values);
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] std::size_t rank(Svd<T, Dimension> const &decomposition, T epsilon = kEpsilonV<T>) noexcept {
        T largest = T{1};
        for (std::size_t index = 0; index < Dimension; ++index) {
            largest = maximum(largest, decomposition.singular_values[index]);
        }
        T const cutoff = epsilon * largest;

        std::size_t result = 0;
        for (std::size_t index = 0; index < Dimension; ++index) {
            if (decomposition.singular_values[index] > cutoff) {
                ++result;
            }
        }
        return result;
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_LINALG_SVD_OPS_HPP
