#ifndef DELTA_GRFX_MATH_MATRIX_MAT4X4_OPS_HPP
#define DELTA_GRFX_MATH_MATRIX_MAT4X4_OPS_HPP

#include "math/matrix/mat3x3_ops.hpp"
#include "math/matrix/mat_ops_detail.hpp"
#include "math/scalar/scalar.hpp"

#include <cstddef>
#include <optional>

namespace delta::grfx::math {
    template<ScalarLike T>
    [[nodiscard]] constexpr T determinant(Mat<T, 4, 4> value) noexcept {
        T result{};
        for (std::size_t col = 0; col < 4; ++col) {
            T const minor_determinant = determinant(detail::minor(value, 0, col));
            result += detail::signFactor<T>(0, col) * value(0, col) * minor_determinant;
        }
        return result;
    }

    /*
     * 4x4 公式特化仍采用 cofactor / adjugate 形式，避免维护一大段难审查的手展开公式。
     */
    template<ScalarLike T>
    [[nodiscard]] constexpr std::optional<Mat<T, 4, 4>> inverse(Mat<T, 4, 4> value, T epsilon = kEpsilonV<T>) noexcept {
        T const det = determinant(value);
        if (abs(det) <= epsilon) {
            return std::nullopt;
        }

        Mat<T, 4, 4> result{};
        T const      inv_det = T{1} / det;
        for (std::size_t row = 0; row < 4; ++row) {
            for (std::size_t col = 0; col < 4; ++col) {
                auto const mirrored                = detail::mirror(row, col);
                T const    minor_det               = determinant(detail::minor(value, row, col));
                T const    cofactor_value          = detail::signFactor<T>(row, col) * minor_det;
                result(mirrored.row, mirrored.col) = cofactor_value * inv_det;
            }
        }
        return result;
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_MATRIX_MAT4X4_OPS_HPP
