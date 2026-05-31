#ifndef DELTA_GRFX_MATH_LINALG_HOUSEHOLDER_HPP
#define DELTA_GRFX_MATH_LINALG_HOUSEHOLDER_HPP

#include "math/matrix/mat.hpp"
#include "math/vector/vec_ops.hpp"

#include <cstddef>
#include <optional>

namespace delta::grfx::math {

    /*
     * 构造关于单位法线 normal 的 Householder 超平面反射矩阵。
     *
     *     H = I - 2 n n^T
     *     v' = H v
     *
     * 其中 n 是单位法线，H 会把向量 v 关于垂直于 n 的超平面镜面反射。
     * 对单位法线 n，有：
     *
     *     householder(n) * v == reflect(v, n)
     *
     * 本函数不自动归一化 normal；调用方应传入单位法线。
     */
    template<FloatingVectorLike VectorT>
    [[nodiscard]] constexpr std::optional<Mat<typename VectorT::ValueType, VectorT::kDimension, VectorT::kDimension>> householder(
        VectorT                     normal,
        typename VectorT::ValueType epsilon = kEpsilonV<typename VectorT::ValueType>
    ) noexcept {
        using T                                 = typename VectorT::ValueType;
        static constexpr std::size_t kDimension = VectorT::kDimension;

        if (isNearlyZero(normal, epsilon)) {
            return std::nullopt;
        }

        Mat<T, kDimension, kDimension> result = Mat<T, kDimension, kDimension>::identity();
        for (std::size_t row = 0; row < kDimension; ++row) {
            for (std::size_t col = 0; col < kDimension; ++col) {
                result(row, col) -= T{2} * normal[row] * normal[col];
            }
        }
        return result;
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_LINALG_HOUSEHOLDER_HPP
