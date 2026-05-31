#ifndef DELTA_GRFX_MATH_LINALG_SVD_MAT3X3_HPP
#define DELTA_GRFX_MATH_LINALG_SVD_MAT3X3_HPP

#include "math/linalg/svd/detail.hpp"
#include "math/linalg/svd/jacobi.hpp"
#include "math/linalg/svd/types.hpp"
#include "math/matrix.hpp"
#include "math/scalar/scalar.hpp"

namespace delta::grfx::math {

    /*
     * 计算 3x3 实矩阵的完整 SVD：
     *
     *     A = U * diag(singular_values) * Vt
     *
     * singular_values 按降序排列且非负。U 和 Vt 都是正交矩阵；当 A 含镜像或秩亏时，
     * 这里保留数学 SVD 的 O(3) 语义，不强行把 U/V 投影成 SO(3)。
     *
     * 3x3 保留独立入口和 kJacobiSvd3x3MaxSweeps，后续可以针对 polar/TRS 分解单独调参
     * 或替换专用算法，而不影响 4x4 与 N>=5 的通用路径。
     */
    template<FloatingScalarLike T>
    [[nodiscard]] Svd<T, 3> svd(Mat<T, 3, 3> value, T epsilon = kEpsilonV<T>) noexcept {
        T const input_scale = detail::maxAbsElement(value);
        if (input_scale == T{0}) {
            Mat<T, 3, 3> const zero = Mat<T, 3, 3>::zero();
            return detail::assembleSvdFromOrthogonalizedColumns(zero, Mat<T, 3, 3>::identity(), epsilon);
        }

        // 第一步：右侧 Jacobi 旋转正交化 A 的列，得到 working = A * V。
        Mat<T, 3, 3> working       = value / input_scale;
        Mat<T, 3, 3> right_vectors = detail::jacobiRightVectors3x3(working, epsilon);
        Svd<T, 3>    result        = detail::assembleSvdFromOrthogonalizedColumns(working, right_vectors, epsilon);
        result.singular_values *= input_scale;
        return result;
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_LINALG_SVD_MAT3X3_HPP
