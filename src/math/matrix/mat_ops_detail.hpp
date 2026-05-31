#ifndef DELTA_GRFX_MATH_MATRIX_MAT_OPS_DETAIL_HPP
#define DELTA_GRFX_MATH_MATRIX_MAT_OPS_DETAIL_HPP

#include "math/matrix/mat.hpp"
#include "math/scalar/concepts.hpp"

#include <cstddef>

namespace delta::grfx::math::detail {

    struct MatrixIndex {
        std::size_t row = 0;
        std::size_t col = 0;
    };

    /*
     * Cofactor 的符号来自 (-1)^(row + col)，在矩阵上形成正负交错的棋盘格。
     */
    template<ScalarLike T>
    [[nodiscard]] constexpr T signFactor(std::size_t row, std::size_t col) noexcept {
        return ((row + col) % 2U) != 0U ? -T{1} : T{1};
    }

    /*
     * 矩阵索引镜像用于表达转置写入：A(row, col) -> A(col, row)。
     */
    [[nodiscard]] constexpr MatrixIndex mirror(std::size_t row, std::size_t col) noexcept {
        return MatrixIndex{.row = col, .col = row};
    }

    /*
     * 删除指定行列后的 minor matrix，用于 determinant 的 cofactor expansion 和 adjugate inverse。
     */
    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] constexpr Mat<T, Rows - 1, Cols - 1> minor(
        Mat<T, Rows, Cols> value,
        std::size_t        excluded_row,
        std::size_t        excluded_col
    ) noexcept
        requires(Rows > 1 && Cols > 1)
    {
        Mat<T, Rows - 1, Cols - 1> result{};
        std::size_t                minor_row = 0;
        for (std::size_t row = 0; row < Rows; ++row) {
            if (row == excluded_row) {
                continue;
            }

            std::size_t minor_col = 0;
            for (std::size_t col = 0; col < Cols; ++col) {
                if (col == excluded_col) {
                    continue;
                }

                result(minor_row, minor_col) = value(row, col);
                ++minor_col;
            }
            ++minor_row;
        }
        return result;
    }

} // namespace delta::grfx::math::detail

#endif // DELTA_GRFX_MATH_MATRIX_MAT_OPS_DETAIL_HPP
