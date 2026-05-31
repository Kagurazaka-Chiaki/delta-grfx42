#ifndef DELTA_GRFX_MATH_LINALG_SVD_JACOBI_HPP
#define DELTA_GRFX_MATH_LINALG_SVD_JACOBI_HPP

#include "math/linalg/svd/detail.hpp"
#include "math/matrix.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"

#include <cmath>
#include <cstddef>

namespace delta::grfx::math::detail {

    inline constexpr std::size_t kJacobiSvd3x3MaxSweeps       = 48;
    inline constexpr std::size_t kJacobiSvd4x4MaxSweeps       = 64;
    inline constexpr std::size_t kJacobiSvdGenericSweepFactor = 8;

    template<FloatingScalarLike T, std::size_t Dimension>
    void rotateColumns(Mat<T, Dimension, Dimension> &value, std::size_t lhs, std::size_t rhs, T c, T s) noexcept {
        for (std::size_t row = 0; row < Dimension; ++row) {
            T const lhs_value = value(row, lhs);
            T const rhs_value = value(row, rhs);
            value(row, lhs)   = c * lhs_value - s * rhs_value;
            value(row, rhs)   = s * lhs_value + c * rhs_value;
        }
    }

    /*
     * One-sided Jacobi SVD 的基本步骤：右乘一个平面旋转 J，使 working = A * V
     * 的两列更接近正交。持续处理所有列对后，working 的列范数就是奇异值。
     */
    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] bool rotateJacobiColumnPair(
        Mat<T, Dimension, Dimension> &working,
        Mat<T, Dimension, Dimension> &right_vectors,
        std::size_t                   lhs,
        std::size_t                   rhs,
        T                             epsilon
    ) noexcept {
        Vec<T, Dimension> const lhs_column = column(working, lhs);
        Vec<T, Dimension> const rhs_column = column(working, rhs);
        T const                 alpha      = normSquared(lhs_column);
        T const                 beta       = normSquared(rhs_column);
        T const                 gamma      = dot(lhs_column, rhs_column);
        T const                 scale      = maximum(T{1}, maximum(alpha, beta));

        // gamma 是两列的内积；足够小时说明这对列已经正交，不需要继续旋转。
        if (abs(gamma) <= epsilon * scale) {
            return false;
        }

        // 旋转角来自 2x2 Gram 子问题，目标是把这对列的交叉项消到 0。
        T const tau  = (beta - alpha) / (T{2} * gamma);
        T const sign = tau < T{0} ? T{-1} : T{1};
        T const t    = sign / (abs(tau) + std::hypot(T{1}, tau));
        T const c    = T{1} / std::sqrt(T{1} + t * t);
        T const s    = t * c;

        // working 和 right_vectors 必须累积同一个右乘旋转，保持 working = A * V。
        rotateColumns(working, lhs, rhs, c, s);
        rotateColumns(right_vectors, lhs, rhs, c, s);
        return true;
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] Mat<T, Dimension, Dimension> jacobiRightVectors(
        Mat<T, Dimension, Dimension> &working,
        T                             epsilon,
        std::size_t                   max_sweeps
    ) noexcept {
        Mat<T, Dimension, Dimension> right_vectors = Mat<T, Dimension, Dimension>::identity();

        for (std::size_t sweep = 0; sweep < max_sweeps; ++sweep) {
            // 一轮 sweep 尝试把所有列对都推向正交。
            bool changed = false;
            for (std::size_t lhs = 0; lhs + 1 < Dimension; ++lhs) {
                for (std::size_t rhs = lhs + 1; rhs < Dimension; ++rhs) {
                    changed |= rotateJacobiColumnPair(working, right_vectors, lhs, rhs, epsilon);
                }
            }
            if (!changed) {
                // 没有任何列对发生旋转，说明 off-diagonal 已经收敛到阈值内。
                break;
            }
        }

        return right_vectors;
    }

    template<FloatingScalarLike T>
    [[nodiscard]] Mat<T, 3, 3> jacobiRightVectors3x3(Mat<T, 3, 3> &working, T epsilon) noexcept {
        // 3x3 是 polar/TRS 的主力路径，保留独立 sweep 上限方便后续单独收紧或放宽。
        return jacobiRightVectors(working, epsilon, kJacobiSvd3x3MaxSweeps);
    }

    template<FloatingScalarLike T>
    [[nodiscard]] Mat<T, 4, 4> jacobiRightVectors4x4(Mat<T, 4, 4> &working, T epsilon) noexcept {
        // 4x4 保留独立 sweep 上限，避免未来 affine/投影相关场景被通用策略牵连。
        return jacobiRightVectors(working, epsilon, kJacobiSvd4x4MaxSweeps);
    }

    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] Mat<T, Dimension, Dimension> jacobiRightVectorsGeneric(Mat<T, Dimension, Dimension> &working, T epsilon) noexcept
        requires(Dimension >= 5)
    {
        return jacobiRightVectors(working, epsilon, kJacobiSvdGenericSweepFactor * Dimension * Dimension);
    }

} // namespace delta::grfx::math::detail

#endif // DELTA_GRFX_MATH_LINALG_SVD_JACOBI_HPP
