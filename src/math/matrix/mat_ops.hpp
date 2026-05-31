#ifndef DELTA_GRFX_MATH_MATRIX_MAT_OPS_HPP
#define DELTA_GRFX_MATH_MATRIX_MAT_OPS_HPP

#include "math/matrix/mat.hpp"
#include "math/matrix/mat2x2_ops.hpp" // IWYU pragma: export
#include "math/matrix/mat3x3_ops.hpp" // IWYU pragma: export
#include "math/matrix/mat4x4_ops.hpp" // IWYU pragma: export
#include "math/scalar/scalar.hpp"
#include "math/vector/vec.hpp"

#include <cmath>
#include <cstddef>
#include <optional>

namespace delta::grfx::math {
    namespace detail {

        template<ScalarLike T, std::size_t Dimension>
        constexpr void swapRows(Mat<T, Dimension, Dimension> &value, std::size_t lhs, std::size_t rhs) noexcept {
            if (lhs == rhs) {
                return;
            }

            for (std::size_t col = 0; col < Dimension; ++col) {
                T const temp    = value(lhs, col);
                value(lhs, col) = value(rhs, col);
                value(rhs, col) = temp;
            }
        }

    } // namespace detail

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] constexpr Mat<T, Cols, Rows> transpose(Mat<T, Rows, Cols> value) noexcept {
        Mat<T, Cols, Rows> result{};
        for (std::size_t row = 0; row < Rows; ++row) {
            for (std::size_t col = 0; col < Cols; ++col) {
                result(col, row) = value(row, col);
            }
        }
        return result;
    }

    template<ScalarLike T, std::size_t Dimension>
    [[nodiscard]] constexpr Mat<T, Dimension, Dimension> diagonal(Vec<T, Dimension> values) noexcept {
        Mat<T, Dimension, Dimension> result{};
        for (std::size_t index = 0; index < Dimension; ++index) {
            result(index, index) = values[index];
        }
        return result;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] constexpr Vec<T, (Rows < Cols ? Rows : Cols)> diagonal(Mat<T, Rows, Cols> value) noexcept {
        constexpr std::size_t kDiagonalDimension = Rows < Cols ? Rows : Cols;

        Vec<T, kDiagonalDimension> result{};
        for (std::size_t index = 0; index < kDiagonalDimension; ++index) {
            result[index] = value(index, index);
        }
        return result;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] constexpr Mat<T, Rows, Cols> operator+(Mat<T, Rows, Cols> lhs, Mat<T, Rows, Cols> rhs) noexcept {
        Mat<T, Rows, Cols> result{};
        for (std::size_t row = 0; row < Rows; ++row) {
            for (std::size_t col = 0; col < Cols; ++col) {
                result(row, col) = lhs(row, col) + rhs(row, col);
            }
        }
        return result;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] constexpr Mat<T, Rows, Cols> operator-(Mat<T, Rows, Cols> lhs, Mat<T, Rows, Cols> rhs) noexcept {
        Mat<T, Rows, Cols> result{};
        for (std::size_t row = 0; row < Rows; ++row) {
            for (std::size_t col = 0; col < Cols; ++col) {
                result(row, col) = lhs(row, col) - rhs(row, col);
            }
        }
        return result;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] constexpr Mat<T, Rows, Cols> operator-(Mat<T, Rows, Cols> value) noexcept {
        Mat<T, Rows, Cols> result{};
        for (std::size_t row = 0; row < Rows; ++row) {
            for (std::size_t col = 0; col < Cols; ++col) {
                result(row, col) = -value(row, col);
            }
        }
        return result;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] constexpr Mat<T, Rows, Cols> operator*(Mat<T, Rows, Cols> value, T scalar) noexcept {
        Mat<T, Rows, Cols> result{};
        for (std::size_t row = 0; row < Rows; ++row) {
            for (std::size_t col = 0; col < Cols; ++col) {
                result(row, col) = value(row, col) * scalar;
            }
        }
        return result;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] constexpr Mat<T, Rows, Cols> operator*(T scalar, Mat<T, Rows, Cols> value) noexcept {
        return value * scalar;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] constexpr Mat<T, Rows, Cols> operator/(Mat<T, Rows, Cols> value, T scalar) noexcept {
        Mat<T, Rows, Cols> result{};
        for (std::size_t row = 0; row < Rows; ++row) {
            for (std::size_t col = 0; col < Cols; ++col) {
                result(row, col) = value(row, col) / scalar;
            }
        }
        return result;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    constexpr Mat<T, Rows, Cols> &operator+=(Mat<T, Rows, Cols> &lhs, Mat<T, Rows, Cols> rhs) noexcept {
        lhs = lhs + rhs;
        return lhs;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    constexpr Mat<T, Rows, Cols> &operator-=(Mat<T, Rows, Cols> &lhs, Mat<T, Rows, Cols> rhs) noexcept {
        lhs = lhs - rhs;
        return lhs;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    constexpr Mat<T, Rows, Cols> &operator*=(Mat<T, Rows, Cols> &value, T scalar) noexcept {
        value = value * scalar;
        return value;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    constexpr Mat<T, Rows, Cols> &operator/=(Mat<T, Rows, Cols> &value, T scalar) noexcept {
        value = value / scalar;
        return value;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Inner, std::size_t Cols>
    [[nodiscard]] constexpr Mat<T, Rows, Cols> operator*(Mat<T, Rows, Inner> lhs, Mat<T, Inner, Cols> rhs) noexcept {
        Mat<T, Rows, Cols> result{};
        for (std::size_t row = 0; row < Rows; ++row) {
            for (std::size_t col = 0; col < Cols; ++col) {
                for (std::size_t inner = 0; inner < Inner; ++inner) {
                    result(row, col) += lhs(row, inner) * rhs(inner, col);
                }
            }
        }
        return result;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] constexpr Vec<T, Rows> operator*(Mat<T, Rows, Cols> matrix, Vec<T, Cols> vector) noexcept {
        Vec<T, Rows> result{};
        for (std::size_t row = 0; row < Rows; ++row) {
            for (std::size_t col = 0; col < Cols; ++col) {
                result[row] += matrix(row, col) * vector[col];
            }
        }
        return result;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] constexpr bool isNearlyEqual(Mat<T, Rows, Cols> lhs, Mat<T, Rows, Cols> rhs, T epsilon = kEpsilonV<T>) noexcept {
        for (std::size_t row = 0; row < Rows; ++row) {
            for (std::size_t col = 0; col < Cols; ++col) {
                if (!isNearlyEqual(lhs(row, col), rhs(row, col), epsilon)) {
                    return false;
                }
            }
        }
        return true;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] bool isFinite(Mat<T, Rows, Cols> value) noexcept {
        for (std::size_t row = 0; row < Rows; ++row) {
            for (std::size_t col = 0; col < Cols; ++col) {
                if (!isFinite(value(row, col))) {
                    return false;
                }
            }
        }
        return true;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] bool isNaN(Mat<T, Rows, Cols> value) noexcept {
        for (std::size_t row = 0; row < Rows; ++row) {
            for (std::size_t col = 0; col < Cols; ++col) {
                if (isNaN(value(row, col))) {
                    return true;
                }
            }
        }
        return false;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] bool isInf(Mat<T, Rows, Cols> value) noexcept {
        for (std::size_t row = 0; row < Rows; ++row) {
            for (std::size_t col = 0; col < Cols; ++col) {
                if (isInf(value(row, col))) {
                    return true;
                }
            }
        }
        return false;
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] T stableFrobeniusNorm(Mat<T, Rows, Cols> value) noexcept {
        T scale{};
        for (std::size_t row = 0; row < Rows; ++row) {
            for (std::size_t col = 0; col < Cols; ++col) {
                scale = maximum(scale, abs(value(row, col)));
            }
        }
        if (scale == T{0}) {
            return T{0};
        }

        T sum{};
        for (std::size_t row = 0; row < Rows; ++row) {
            for (std::size_t col = 0; col < Cols; ++col) {
                T const component = value(row, col) / scale;
                sum += component * component;
            }
        }
        return scale * std::sqrt(sum);
    }

    template<ScalarLike T, std::size_t Rows, std::size_t Cols>
    [[nodiscard]] std::optional<T> safeFrobeniusNorm(Mat<T, Rows, Cols> value) noexcept {
        if (!isFinite(value)) {
            return std::nullopt;
        }

        T const result = stableFrobeniusNorm(value);
        if (!isFinite(result)) {
            return std::nullopt;
        }
        return result;
    }

    /*
     * 通用 determinant 使用 Gaussian elimination 和 partial pivoting。
     * 行交换会改变 determinant 的符号；消元后 determinant 等于行交换符号乘以
     * upper-triangular 矩阵对角线乘积。
     */
    template<ScalarLike T, std::size_t Dimension>
    [[nodiscard]] constexpr T determinant(Mat<T, Dimension, Dimension> value, T epsilon = kEpsilonV<T>) noexcept
        requires(Dimension != 2 && Dimension != 3 && Dimension != 4)
    {
        Mat<T, Dimension, Dimension> working = value;
        T                            result  = T{1};

        for (std::size_t pivot_col = 0; pivot_col < Dimension; ++pivot_col) {
            std::size_t pivot_row = pivot_col;
            T           pivot_abs = abs(working(pivot_row, pivot_col));
            for (std::size_t row = pivot_col + 1; row < Dimension; ++row) {
                T const candidate_abs = abs(working(row, pivot_col));
                if (candidate_abs > pivot_abs) {
                    pivot_abs = candidate_abs;
                    pivot_row = row;
                }
            }

            if (pivot_abs <= epsilon) {
                return T{};
            }

            if (pivot_row != pivot_col) {
                detail::swapRows(working, pivot_col, pivot_row);
                result = -result;
            }

            T const pivot = working(pivot_col, pivot_col);
            result *= pivot;

            for (std::size_t row = pivot_col + 1; row < Dimension; ++row) {
                T const factor = working(row, pivot_col) / pivot;
                if (isNearlyZero(factor, epsilon)) {
                    continue;
                }

                for (std::size_t col = pivot_col; col < Dimension; ++col) {
                    working(row, col) -= factor * working(pivot_col, col);
                }
            }
        }

        return result;
    }

    /*
     * 使用 Gauss-Jordan elimination 计算方阵逆矩阵。
     *
     * 数学上是在增广矩阵上做初等行变换：
     *
     *     [ A | I ]  ->  [ I | A^-1 ]
     *
     * 对第 k 列选择 pivot p = A(r, k)，交换第 r 行和第 k 行，然后把 pivot 行归一化：
     *
     *     R_k <- R_k / p
     *
     * 再用归一化后的 pivot 行消去其它行第 k 列的系数：
     *
     *     R_i <- R_i - A(i, k) * R_k, i != k
     *
     * 每一列选择绝对值最大的 pivot row 做 partial pivoting，降低数值误差并处理需要换行的矩阵。
     * 如果 pivot 近似为 0，矩阵不可逆或病态到超过当前 epsilon，返回 std::nullopt。
     */
    template<ScalarLike T, std::size_t Dimension>
    [[nodiscard]] constexpr std::optional<Mat<T, Dimension, Dimension>> inverse(
        Mat<T, Dimension, Dimension> value,
        T                            epsilon = kEpsilonV<T>
    ) noexcept
        requires(Dimension != 2 && Dimension != 3 && Dimension != 4)
    {
        Mat<T, Dimension, Dimension> working = value;
        Mat<T, Dimension, Dimension> result  = Mat<T, Dimension, Dimension>::identity();

        for (std::size_t pivot_col = 0; pivot_col < Dimension; ++pivot_col) {
            std::size_t pivot_row = pivot_col;
            T           pivot_abs = abs(working(pivot_row, pivot_col));
            for (std::size_t row = pivot_col + 1; row < Dimension; ++row) {
                T const candidate_abs = abs(working(row, pivot_col));
                if (candidate_abs > pivot_abs) {
                    pivot_abs = candidate_abs;
                    pivot_row = row;
                }
            }

            if (pivot_abs <= epsilon) {
                return std::nullopt;
            }

            if (pivot_row != pivot_col) {
                detail::swapRows(working, pivot_col, pivot_row);
                detail::swapRows(result, pivot_col, pivot_row);
            }

            T const pivot = working(pivot_col, pivot_col);
            for (std::size_t col = 0; col < Dimension; ++col) {
                working(pivot_col, col) /= pivot;
                result(pivot_col, col) /= pivot;
            }

            for (std::size_t row = 0; row < Dimension; ++row) {
                if (row == pivot_col) {
                    continue;
                }

                T const factor = working(row, pivot_col);
                if (isNearlyZero(factor, epsilon)) {
                    continue;
                }

                for (std::size_t col = 0; col < Dimension; ++col) {
                    working(row, col) -= factor * working(pivot_col, col);
                    result(row, col) -= factor * result(pivot_col, col);
                }
            }
        }

        return result;
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_MATRIX_MAT_OPS_HPP
