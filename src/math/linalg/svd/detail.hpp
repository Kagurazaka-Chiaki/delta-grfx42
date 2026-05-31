#ifndef DELTA_GRFX_MATH_LINALG_SVD_DETAIL_HPP
#define DELTA_GRFX_MATH_LINALG_SVD_DETAIL_HPP

#include "math/linalg/svd/types.hpp"
#include "math/matrix.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"

#include <array>
#include <cmath>
#include <cstddef>

namespace delta::grfx::math::detail {

    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] Vec<T, Dimension> column(Mat<T, Dimension, Dimension> value, std::size_t col) noexcept {
        Vec<T, Dimension> result{};
        for (std::size_t row = 0; row < Dimension; ++row) {
            result[row] = value(row, col);
        }
        return result;
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] constexpr T maxAbsElement(Mat<T, Dimension, Dimension> value) noexcept {
        T result{};
        for (std::size_t row = 0; row < Dimension; ++row) {
            for (std::size_t col = 0; col < Dimension; ++col) {
                result = maximum(result, abs(value(row, col)));
            }
        }
        return result;
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    constexpr void setColumn(Mat<T, Dimension, Dimension> &value, std::size_t col, Vec<T, Dimension> column_value) noexcept {
        for (std::size_t row = 0; row < Dimension; ++row) {
            value(row, col) = column_value[row];
        }
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] constexpr Vec<T, Dimension> basisVector(std::size_t axis) noexcept {
        Vec<T, Dimension> result{};
        result[axis] = T{1};
        return result;
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    constexpr void swapColumns(Mat<T, Dimension, Dimension> &value, std::size_t lhs, std::size_t rhs) noexcept {
        if (lhs == rhs) {
            return;
        }

        for (std::size_t row = 0; row < Dimension; ++row) {
            T const temp    = value(row, lhs);
            value(row, lhs) = value(row, rhs);
            value(row, rhs) = temp;
        }
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] Vec<T, Dimension> columnNorms(Mat<T, Dimension, Dimension> value) noexcept {
        Vec<T, Dimension> result{};
        for (std::size_t col = 0; col < Dimension; ++col) {
            result[col] = length(column(value, col));
        }
        return result;
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    constexpr void sortSvdColumnsDescending(
        Vec<T, Dimension>            &singular_values,
        Mat<T, Dimension, Dimension> &left_columns,
        Mat<T, Dimension, Dimension> &right_columns
    ) noexcept {
        for (std::size_t index = 0; index + 1 < Dimension; ++index) {
            // 奇异值排序必须同步移动 U/V 的列，否则重构关系会被破坏。
            std::size_t best = index;
            for (std::size_t candidate = index + 1; candidate < Dimension; ++candidate) {
                if (singular_values[candidate] > singular_values[best]) {
                    best = candidate;
                }
            }

            if (best == index) {
                continue;
            }

            T const temp           = singular_values[index];
            singular_values[index] = singular_values[best];
            singular_values[best]  = temp;
            swapColumns(left_columns, index, best);
            swapColumns(right_columns, index, best);
        }
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] Vec<T, Dimension> normalizedOrZero(Vec<T, Dimension> value, T epsilon) noexcept {
        T const value_length = length(value);
        if (isNearlyZero(value_length, epsilon)) {
            return {};
        }
        return value / value_length;
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] Vec<T, Dimension> rejectFromKnownColumns(
        Vec<T, Dimension>                  value,
        Mat<T, Dimension, Dimension>       known_columns,
        std::array<bool, Dimension> const &known
    ) noexcept {
        Vec<T, Dimension> result = value;
        for (std::size_t col = 0; col < Dimension; ++col) {
            if (!known[col]) {
                continue;
            }

            Vec<T, Dimension> const axis = column(known_columns, col);
            // 从候选向量中剔除已经确定的正交基方向，保留剩余自由分量。
            result -= dot(result, axis) * axis;
        }
        return result;
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] Vec<T, Dimension> completionColumn(
        Mat<T, Dimension, Dimension>       known_columns,
        std::array<bool, Dimension> const &known,
        T                                  epsilon
    ) noexcept {
        Vec<T, Dimension> best{};
        T                 best_norm_squared = T{-1};
        for (std::size_t axis = 0; axis < Dimension; ++axis) {
            // 选择和已知列最不共线的坐标轴，降低秩亏补基时的数值放大。
            Vec<T, Dimension> const candidate              = rejectFromKnownColumns(basisVector<T, Dimension>(axis), known_columns, known);
            T const                 candidate_norm_squared = normSquared(candidate);
            if (candidate_norm_squared > best_norm_squared) {
                best              = candidate;
                best_norm_squared = candidate_norm_squared;
            }
        }

        if (best_norm_squared > epsilon * epsilon) {
            return best / std::sqrt(best_norm_squared);
        }

        return {};
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    void completeOrthonormalColumns(Mat<T, Dimension, Dimension> &columns, std::array<bool, Dimension> &known, T epsilon) noexcept {
        for (std::size_t col = 0; col < Dimension; ++col) {
            if (known[col]) {
                continue;
            }

            // 零奇异值对应的左奇异向量没有唯一解，用正交补保持 U 为完整正交矩阵。
            Vec<T, Dimension> const completed = completionColumn(columns, known, epsilon);
            setColumn(columns, col, completed);
            known[col] = !isNearlyZero(completed, epsilon);
        }
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] Svd<T, Dimension> assembleSvdFromOrthogonalizedColumns(
        Mat<T, Dimension, Dimension> working,
        Mat<T, Dimension, Dimension> right_vectors,
        T                            epsilon
    ) noexcept {
        Svd<T, Dimension> result{};

        // 正交列的长度就是奇异值，排序时同步移动左右奇异向量。
        result.singular_values = columnNorms(working);
        sortSvdColumnsDescending(result.singular_values, working, right_vectors);

        Mat<T, Dimension, Dimension> u_columns = Mat<T, Dimension, Dimension>::zero();
        std::array<bool, Dimension>  has_column{};
        T const                      singular_cutoff = epsilon * maximum(T{1}, result.singular_values[0]);

        // 非零奇异值列满足 u_i = (A * v_i) / sigma_i。
        for (std::size_t col = 0; col < Dimension; ++col) {
            T const sigma = result.singular_values[col];
            if (sigma <= singular_cutoff) {
                continue;
            }

            Vec<T, Dimension> candidate = column(working, col) / sigma;
            // 秩接近退化时做一次 Gram-Schmidt 清理，避免重复方向污染 U。
            candidate = rejectFromKnownColumns(candidate, u_columns, has_column);
            candidate = normalizedOrZero(candidate, epsilon);
            if (isNearlyZero(candidate, epsilon)) {
                continue;
            }

            setColumn(u_columns, col, candidate);
            has_column[col] = true;
        }

        // 零奇异值方向用正交补补齐，保证返回完整 SVD 而不是 thin SVD。
        completeOrthonormalColumns(u_columns, has_column, epsilon);
        result.u   = u_columns;
        result.v_t = transpose(right_vectors);
        return result;
    }

} // namespace delta::grfx::math::detail

#endif // DELTA_GRFX_MATH_LINALG_SVD_DETAIL_HPP
