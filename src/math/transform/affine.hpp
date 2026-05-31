#ifndef DELTA_GRFX_MATH_TRANSFORM_AFFINE_HPP
#define DELTA_GRFX_MATH_TRANSFORM_AFFINE_HPP

#include "core/types.hpp"
#include "math/matrix.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"

#include <optional>

namespace delta::grfx::math {

    template<FloatingScalarLike T>
    struct Affine3T {
        Mat<T, 3, 3> linear      = Mat<T, 3, 3>::identity();
        Vec<T, 3>    translation = {};
    };

    using Affine3  = Affine3T<Scalar>;
    using Affine3f = Affine3T<core::f32>;
    using Affine3d = Affine3T<core::f64>;

    template<FloatingScalarLike T>
    [[nodiscard]] bool isAffine(Mat<T, 4, 4> value, T epsilon = kEpsilonV<T>) noexcept {
        return isFinite(value) && isNearlyEqual(value(3, 0), T{0}, epsilon) &&
               isNearlyEqual(value(3, 1), T{0}, epsilon) &&
               isNearlyEqual(value(3, 2), T{0}, epsilon) &&
               isNearlyEqual(value(3, 3), T{1}, epsilon);
    }

    template<FloatingScalarLike T>
    [[nodiscard]] std::optional<Affine3T<T>> tryAffineFromMat4(
        Mat<T, 4, 4> value,
        T            epsilon = kEpsilonV<T>
    ) noexcept {
        if (!isAffine(value, epsilon)) {
            return std::nullopt;
        }

        Affine3T<T> result{};
        for (std::size_t row = 0; row < 3; ++row) {
            for (std::size_t col = 0; col < 3; ++col) {
                result.linear(row, col) = value(row, col);
            }
            result.translation[row] = value(row, 3);
        }
        return result;
    }

    template<FloatingScalarLike T>
    [[nodiscard]] Mat<T, 4, 4> affineToMat4(Affine3T<T> value) noexcept {
        Mat<T, 4, 4> result = Mat<T, 4, 4>::identity();
        for (std::size_t row = 0; row < 3; ++row) {
            for (std::size_t col = 0; col < 3; ++col) {
                result(row, col) = value.linear(row, col);
            }
            result(row, 3) = value.translation[row];
        }
        return result;
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_TRANSFORM_AFFINE_HPP
