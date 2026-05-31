#ifndef DELTA_GRFX_MATH_MATRIX_MAT3X3_OPS_HPP
#define DELTA_GRFX_MATH_MATRIX_MAT3X3_OPS_HPP

#include "math/matrix/mat2x2_ops.hpp"
#include "math/matrix/mat_ops_detail.hpp"
#include "math/scalar/scalar.hpp"

#include <cstddef>
#include <optional>

namespace delta::grfx::math {
    template<ScalarLike T>
    [[nodiscard]] constexpr T determinant(Mat<T, 3, 3> value) noexcept {
        return value(0, 0) * (value(1, 1) * value(2, 2) - value(1, 2) * value(2, 1)) -
               value(0, 1) * (value(1, 0) * value(2, 2) - value(1, 2) * value(2, 0)) +
               value(0, 2) * (value(1, 0) * value(2, 1) - value(1, 1) * value(2, 0));
    }

    /*
     * 公式特化使用 A^-1 = adj(A) / det(A)。
     * adj(A) 是 cofactor matrix 的转置，因此 result(col, row) 写入 C(row, col) / det(A)。
     */
    template<ScalarLike T>
    [[nodiscard]] constexpr std::optional<Mat<T, 3, 3>> inverse(Mat<T, 3, 3> value, T epsilon = kEpsilonV<T>) noexcept {
        T const det = determinant(value);
        if (abs(det) <= epsilon) {
            return std::nullopt;
        }

        Mat<T, 3, 3> result{};
        T const      inv_det = T{1} / det;
        for (std::size_t row = 0; row < 3; ++row) {
            for (std::size_t col = 0; col < 3; ++col) {
                auto const mirrored                = detail::mirror(row, col);
                T const    minor_det               = determinant(detail::minor(value, row, col));
                T const    cofactor_value          = detail::signFactor<T>(row, col) * minor_det;
                result(mirrored.row, mirrored.col) = cofactor_value * inv_det;
            }
        }
        return result;
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_MATRIX_MAT3X3_OPS_HPP
