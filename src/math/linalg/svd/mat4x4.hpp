#ifndef DELTA_GRFX_MATH_LINALG_SVD_MAT4X4_HPP
#define DELTA_GRFX_MATH_LINALG_SVD_MAT4X4_HPP

#include "math/linalg/svd/detail.hpp"
#include "math/linalg/svd/jacobi.hpp"
#include "math/linalg/svd/types.hpp"
#include "math/matrix.hpp"
#include "math/scalar/scalar.hpp"

namespace delta::grfx::math {

    /*
     * 4x4 仍使用固定维度 one-sided Jacobi。它和通用实现同源，
     * 但保留独立入口和 kJacobiSvd4x4MaxSweeps，方便后续按 affine/投影场景单独调参，
     * 或替换为更强的小矩阵专用实现。
     */
    template<FloatingScalarLike T>
    [[nodiscard]] Svd<T, 4> svd(Mat<T, 4, 4> value, T epsilon = kEpsilonV<T>) noexcept {
        T const input_scale = detail::maxAbsElement(value);
        if (input_scale == T{0}) {
            Mat<T, 4, 4> const zero = Mat<T, 4, 4>::zero();
            return detail::assembleSvdFromOrthogonalizedColumns(zero, Mat<T, 4, 4>::identity(), epsilon);
        }

        Mat<T, 4, 4> working       = value / input_scale;
        Mat<T, 4, 4> right_vectors = detail::jacobiRightVectors4x4(working, epsilon);
        Svd<T, 4>    result        = detail::assembleSvdFromOrthogonalizedColumns(working, right_vectors, epsilon);
        result.singular_values *= input_scale;
        return result;
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_LINALG_SVD_MAT4X4_HPP
