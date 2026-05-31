#ifndef DELTA_GRFX_MATH_LINALG_SVD_GENERIC_HPP
#define DELTA_GRFX_MATH_LINALG_SVD_GENERIC_HPP

#include "math/linalg/svd/detail.hpp"
#include "math/linalg/svd/jacobi.hpp"
#include "math/linalg/svd/types.hpp"
#include "math/matrix.hpp"
#include "math/scalar/scalar.hpp"

#include <cstddef>

namespace delta::grfx::math {

    /*
     * N >= 5 的固定尺寸方阵走通用 one-sided Jacobi。这里不处理动态矩阵，
     * Dimension 仍然是编译期常量，匹配项目当前 Mat<T, N, N> 的设计。
     */
    template<FloatingScalarLike T, std::size_t Dimension>
    [[nodiscard]] Svd<T, Dimension> svd(Mat<T, Dimension, Dimension> value, T epsilon = kEpsilonV<T>) noexcept
        requires(Dimension >= 5)
    {
        T const input_scale = detail::maxAbsElement(value);
        if (input_scale == T{0}) {
            Mat<T, Dimension, Dimension> const zero = Mat<T, Dimension, Dimension>::zero();
            return detail::assembleSvdFromOrthogonalizedColumns(zero, Mat<T, Dimension, Dimension>::identity(), epsilon);
        }

        Mat<T, Dimension, Dimension> working       = value / input_scale;
        Mat<T, Dimension, Dimension> right_vectors = detail::jacobiRightVectorsGeneric(working, epsilon);
        Svd<T, Dimension>            result        = detail::assembleSvdFromOrthogonalizedColumns(working, right_vectors, epsilon);
        result.singular_values *= input_scale;
        return result;
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_LINALG_SVD_GENERIC_HPP
