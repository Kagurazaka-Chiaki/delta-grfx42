#ifndef DELTA_GRFX_MATH_LINALG_SVD_MAT2X2_HPP
#define DELTA_GRFX_MATH_LINALG_SVD_MAT2X2_HPP

#include "math/linalg/svd/detail.hpp"
#include "math/linalg/svd/types.hpp"
#include "math/matrix.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"

#include <cmath>

namespace delta::grfx::math {
    namespace detail {

        template<FloatingScalarLike T>
        [[nodiscard]] Vec<T, 2> normalizedEigenvector2x2(T a, T b, T d, T lambda, T epsilon) noexcept {
            Vec<T, 2> candidate{b, lambda - a};
            if (isNearlyZero(candidate, epsilon)) {
                candidate = {lambda - d, b};
            }
            return normalizedOrZero(candidate, epsilon);
        }

    } // namespace detail

    /*
     * 2x2 使用 A^T A 的闭式特征分解求右奇异向量。
     * 左奇异向量仍由 u_i = A v_i / sigma_i 构造，并在秩亏时补正交基。
     */
    template<FloatingScalarLike T>
    [[nodiscard]] Svd<T, 2> svd(Mat<T, 2, 2> value, T epsilon = kEpsilonV<T>) noexcept {
        T const input_scale = detail::maxAbsElement(value);
        if (input_scale == T{0}) {
            Mat<T, 2, 2> const zero = Mat<T, 2, 2>::zero();
            return detail::assembleSvdFromOrthogonalizedColumns(zero, Mat<T, 2, 2>::identity(), epsilon);
        }

        Mat<T, 2, 2> const normalized = value / input_scale;
        Vec<T, 2> const    col0       = detail::column(normalized, 0);
        Vec<T, 2> const    col1       = detail::column(normalized, 1);

        T const a     = normSquared(col0);
        T const b     = dot(col0, col1);
        T const d     = normSquared(col1);
        T const scale = maximum(T{1}, maximum(a, d));

        Mat<T, 2, 2> right_vectors = Mat<T, 2, 2>::identity();

        if (abs(b) <= epsilon * scale) {
            if (d > a) {
                right_vectors = {
                    {T{0}, T{1}},
                    {T{1}, T{0}},
                };
            }
        } else {
            T const half_trace = T{0.5} * (a + d);
            T const delta      = T{0.5} * (a - d);
            T const radius     = std::hypot(delta, b);
            T const lambda0    = half_trace + radius;

            Vec<T, 2> first = detail::normalizedEigenvector2x2(a, b, d, lambda0, epsilon);
            if (isNearlyZero(first, epsilon)) {
                first = {T{1}, T{0}};
            }
            Vec<T, 2> const second{-first[1], first[0]};
            detail::setColumn(right_vectors, 0, first);
            detail::setColumn(right_vectors, 1, second);
        }

        Mat<T, 2, 2> working = normalized * right_vectors;
        Svd<T, 2>    result  = detail::assembleSvdFromOrthogonalizedColumns(working, right_vectors, epsilon);
        result.singular_values *= input_scale;
        return result;
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_LINALG_SVD_MAT2X2_HPP
