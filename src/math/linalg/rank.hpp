#ifndef DELTA_GRFX_MATH_LINALG_RANK_HPP
#define DELTA_GRFX_MATH_LINALG_RANK_HPP

#include "math/linalg/svd.hpp"
#include "math/matrix.hpp"
#include "math/scalar/scalar.hpp"

#include <cstddef>

namespace delta::grfx::math {

    /*
     * 直接计算固定尺寸方阵的数值秩。
     *
     * rank(Svd) 用于复用已有分解结果；rank(Mat) 是面向矩阵本身的便捷入口，
     * 当前通过 SVD 的非零奇异值数量定义数值秩。
     */
    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] std::size_t rank(Mat<T, Dimension, Dimension> value, T epsilon = kEpsilonV<T>) noexcept {
        return rank(svd(value, epsilon), epsilon);
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_LINALG_RANK_HPP
