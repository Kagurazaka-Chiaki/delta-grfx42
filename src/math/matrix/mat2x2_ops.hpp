#ifndef DELTA_GRFX_MATH_MATRIX_MAT2X2_OPS_HPP
#define DELTA_GRFX_MATH_MATRIX_MAT2X2_OPS_HPP

#include "math/matrix/mat.hpp"
#include "math/scalar/scalar.hpp"

#include <optional>

namespace delta::grfx::math {
    template<ScalarLike T>
    [[nodiscard]] constexpr T determinant(Mat<T, 2, 2> value) noexcept {
        return value(0, 0) * value(1, 1) - value(0, 1) * value(1, 0);
    }

    template<ScalarLike T>
    [[nodiscard]] constexpr std::optional<Mat<T, 2, 2>> inverse(Mat<T, 2, 2> value, T epsilon = kEpsilonV<T>) noexcept {
        T const det = determinant(value);
        if (abs(det) <= epsilon) {
            return std::nullopt;
        }

        T const inv_det = T{1} / det;
        return Mat<T, 2, 2>{
            { value(1, 1) * inv_det, -value(0, 1) * inv_det},
            {-value(1, 0) * inv_det,  value(0, 0) * inv_det},
        };
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_MATRIX_MAT2X2_OPS_HPP
