#ifndef DELTA_GRFX_MATH_TRANSFORM_TRS_HPP
#define DELTA_GRFX_MATH_TRANSFORM_TRS_HPP

#include "core/types.hpp"
#include "math/lie/so3.hpp"
#include "math/linalg/polar.hpp"
#include "math/matrix.hpp"
#include "math/scalar/scalar.hpp"
#include "math/transform/affine.hpp"
#include "math/vector.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

namespace delta::grfx::math {
    namespace detail {

        template<FloatingScalarLike T>
        [[nodiscard]] Vec<T, 3> transformColumn(Mat<T, 3, 3> value, std::size_t col) noexcept {
            return {value(0, col), value(1, col), value(2, col)};
        }

        template<FloatingScalarLike T>
        void setTransformColumn(Mat<T, 3, 3> &value, std::size_t col, Vec<T, 3> column) noexcept {
            value(0, col) = column.x;
            value(1, col) = column.y;
            value(2, col) = column.z;
        }

        template<FloatingScalarLike T>
        void flipTransformColumn(Mat<T, 3, 3> &value, std::size_t col) noexcept {
            for (std::size_t row = 0; row < 3; ++row) {
                value(row, col) = -value(row, col);
            }
        }

        template<FloatingScalarLike T>
        [[nodiscard]] std::size_t maxAbsIndex(Vec<T, 3> value) noexcept {
            std::size_t result = 0;
            if (abs(value[1]) > abs(value[result])) {
                result = 1;
            }
            if (abs(value[2]) > abs(value[result])) {
                result = 2;
            }
            return result;
        }

        template<FloatingScalarLike T>
        [[nodiscard]] T maxAbsComponent(Vec<T, 3> value) noexcept {
            return maximum(abs(value.x), maximum(abs(value.y), abs(value.z)));
        }

        template<FloatingScalarLike T>
        [[nodiscard]] Vec<T, 3> transformBasisVector(std::size_t axis) noexcept {
            Vec<T, 3> result{};
            result[axis] = T{1};
            return result;
        }

        template<FloatingScalarLike T>
        [[nodiscard]] Vec<T, 3> rejectFromKnownTransformColumns(
            Vec<T, 3>                  value,
            Mat<T, 3, 3>               known_columns,
            std::array<bool, 3> const &known
        ) noexcept {
            Vec<T, 3> result = value;
            for (std::size_t col = 0; col < 3; ++col) {
                if (!known[col]) {
                    continue;
                }
                Vec<T, 3> const axis = transformColumn(known_columns, col);
                result -= dot(result, axis) * axis;
            }
            return result;
        }

        template<FloatingScalarLike T>
        [[nodiscard]] Vec<T, 3> completeTransformColumn(
            Mat<T, 3, 3>               known_columns,
            std::array<bool, 3> const &known,
            T                          epsilon
        ) noexcept {
            Vec<T, 3> best{};
            T         best_norm_squared = T{-1};
            for (std::size_t axis = 0; axis < 3; ++axis) {
                Vec<T, 3> const candidate = rejectFromKnownTransformColumns(
                    transformBasisVector<T>(axis),
                    known_columns,
                    known
                );
                T const candidate_norm_squared = normSquared(candidate);
                if (candidate_norm_squared > best_norm_squared) {
                    best              = candidate;
                    best_norm_squared = candidate_norm_squared;
                }
            }

            if (best_norm_squared <= epsilon * epsilon) {
                return {};
            }
            return best / std::sqrt(best_norm_squared);
        }

        template<FloatingScalarLike T>
        void completeTransformOrthonormalColumns(
            Mat<T, 3, 3>        &columns,
            std::array<bool, 3> &known,
            T                    epsilon
        ) noexcept {
            for (std::size_t col = 0; col < 3; ++col) {
                if (known[col]) {
                    continue;
                }
                Vec<T, 3> const completed = completeTransformColumn(columns, known, epsilon);
                setTransformColumn(columns, col, completed);
                known[col] = !isNearlyZero(completed, epsilon);
            }
        }

        template<FloatingScalarLike T>
        [[nodiscard]] T relativeTransformResidual(Mat<T, 3, 3> actual, Mat<T, 3, 3> expected) noexcept {
            T const denominator = maximum(T{1}, stableFrobeniusNorm(expected));
            return stableFrobeniusNorm(actual - expected) / denominator;
        }

    } // namespace detail

    template<FloatingScalarLike T>
    struct TrsDecompositionT {
        Vec<T, 3> translation = {};
        SO3T<T>   rotation    = SO3T<T>::identity();
        Vec<T, 3> scale{T{1}, T{1}, T{1}};
    };

    using TrsDecomposition  = TrsDecompositionT<Scalar>;
    using TrsDecompositionf = TrsDecompositionT<core::f32>;
    using TrsDecompositiond = TrsDecompositionT<core::f64>;

    template<FloatingScalarLike T>
    struct TrsProjectionT {
        TrsDecompositionT<T> trs{};
        Mat<T, 3, 3>         symmetric = Mat<T, 3, 3>::zero();
        T                    shear_error{};
        T                    reconstruction_error{};
        bool                 had_reflection = false;
    };

    using TrsProjection  = TrsProjectionT<Scalar>;
    using TrsProjectionf = TrsProjectionT<core::f32>;
    using TrsProjectiond = TrsProjectionT<core::f64>;

    template<FloatingScalarLike T>
    [[nodiscard]] Mat<T, 4, 4> composeTrs(Vec<T, 3> translation, SO3T<T> rotation, Vec<T, 3> scale) noexcept {
        Mat<T, 4, 4>       result          = Mat<T, 4, 4>::identity();
        Mat<T, 3, 3> const rotation_matrix = rotation.toMat3();

        for (std::size_t row = 0; row < 3; ++row) {
            for (std::size_t col = 0; col < 3; ++col) {
                result(row, col) = rotation_matrix(row, col) * scale[col];
            }
            result(row, 3) = translation[row];
        }
        return result;
    }

    template<FloatingScalarLike T>
    [[nodiscard]] Mat<T, 4, 4> composeTrs(TrsDecompositionT<T> value) noexcept {
        return composeTrs(value.translation, value.rotation, value.scale);
    }

    template<FloatingScalarLike T>
    [[nodiscard]] std::optional<TrsDecompositionT<T>> tryDecomposeTrsExact(
        Affine3T<T> value,
        T           epsilon = kEpsilonV<T>
    ) noexcept {
        if (!isFinite(value.linear) || !isFinite(value.translation)) {
            return std::nullopt;
        }

        TrsDecompositionT<T> result{};
        result.translation = value.translation;

        Mat<T, 3, 3>        rotation_columns = Mat<T, 3, 3>::zero();
        std::array<bool, 3> has_column{};
        Vec<T, 3>           scale{};
        T const             numeric_tolerance = maximum(T{100} * epsilon, T{100} * kEpsilonV<T>);
        for (std::size_t col = 0; col < 3; ++col) {
            Vec<T, 3> const linear_column = detail::transformColumn(value.linear, col);
            scale[col]                    = stableLength(linear_column);
        }

        T const scale_cutoff = epsilon * maximum(T{1}, detail::maxAbsComponent(scale));
        for (std::size_t col = 0; col < 3; ++col) {
            if (scale[col] <= scale_cutoff) {
                continue;
            }

            Vec<T, 3> const axis = detail::transformColumn(value.linear, col) / scale[col];
            for (std::size_t known_col = 0; known_col < col; ++known_col) {
                if (has_column[known_col] && abs(dot(axis, detail::transformColumn(rotation_columns, known_col))) > numeric_tolerance) {
                    return std::nullopt;
                }
            }

            detail::setTransformColumn(rotation_columns, col, axis);
            has_column[col] = true;
        }

        detail::completeTransformOrthonormalColumns(rotation_columns, has_column, epsilon);
        if (determinant(rotation_columns) < T{0}) {
            std::size_t const axis = detail::maxAbsIndex(scale);
            scale[axis]            = -scale[axis];
            detail::flipTransformColumn(rotation_columns, axis);
        }

        std::optional<SO3T<T>> const rotation = SO3T<T>::tryFromMat3(rotation_columns, numeric_tolerance);
        if (!rotation.has_value()) {
            return std::nullopt;
        }

        result.rotation = *rotation;
        result.scale    = scale;

        Mat<T, 3, 3> const reconstructed = (*rotation).toMat3() * diagonal(scale);
        if (detail::relativeTransformResidual(reconstructed, value.linear) > numeric_tolerance) {
            return std::nullopt;
        }

        return result;
    }

    template<FloatingScalarLike T>
    [[nodiscard]] std::optional<TrsDecompositionT<T>> tryDecomposeTrsExact(
        Mat<T, 4, 4> value,
        T            epsilon = kEpsilonV<T>
    ) noexcept {
        std::optional<Affine3T<T>> const affine = tryAffineFromMat4(value, epsilon);
        if (!affine.has_value()) {
            return std::nullopt;
        }
        return tryDecomposeTrsExact(*affine, epsilon);
    }

    template<FloatingScalarLike T>
    [[nodiscard]] std::optional<TrsProjectionT<T>> projectAffineToTrsPolar(
        Affine3T<T> value,
        T           epsilon = kEpsilonV<T>
    ) noexcept {
        if (!isFinite(value.linear) || !isFinite(value.translation)) {
            return std::nullopt;
        }

        PolarDecomposition<T, 3> const polar = polarDecomposition(value.linear, epsilon);
        if (!isFinite(polar.orthogonal) || !isFinite(polar.symmetric)) {
            return std::nullopt;
        }

        Mat<T, 3, 3> rotation_matrix = polar.orthogonal;
        Vec<T, 3>    scale           = diagonal(polar.symmetric);
        bool const   had_reflection  = determinant(rotation_matrix) < T{0};
        if (had_reflection) {
            std::size_t const axis = detail::maxAbsIndex(scale);
            scale[axis]            = -scale[axis];
            detail::flipTransformColumn(rotation_matrix, axis);
        }

        T const                      numeric_tolerance = maximum(T{100} * epsilon, T{100} * kEpsilonV<T>);
        std::optional<SO3T<T>> const rotation          = SO3T<T>::tryFromMat3(rotation_matrix, numeric_tolerance);
        if (!rotation.has_value()) {
            return std::nullopt;
        }

        TrsProjectionT<T> result{};
        result.trs = TrsDecompositionT<T>{
            .translation = value.translation,
            .rotation    = *rotation,
            .scale       = scale,
        };
        result.symmetric = polar.symmetric;

        Mat<T, 3, 3> const diagonal_symmetric = diagonal(diagonal(polar.symmetric));
        T const            symmetric_norm     = maximum(stableFrobeniusNorm(polar.symmetric), std::numeric_limits<T>::min());
        T const            linear_norm        = maximum(stableFrobeniusNorm(value.linear), std::numeric_limits<T>::min());
        Mat<T, 3, 3> const projected_linear   = (*rotation).toMat3() * diagonal(scale);

        result.shear_error          = stableFrobeniusNorm(polar.symmetric - diagonal_symmetric) / symmetric_norm;
        result.reconstruction_error = stableFrobeniusNorm(value.linear - projected_linear) / linear_norm;
        result.had_reflection       = had_reflection;
        return result;
    }

    template<FloatingScalarLike T>
    [[nodiscard]] std::optional<TrsProjectionT<T>> projectAffineToTrsPolar(
        Mat<T, 4, 4> value,
        T            epsilon = kEpsilonV<T>
    ) noexcept {
        std::optional<Affine3T<T>> const affine = tryAffineFromMat4(value, epsilon);
        if (!affine.has_value()) {
            return std::nullopt;
        }
        return projectAffineToTrsPolar(*affine, epsilon);
    }

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_TRANSFORM_TRS_HPP
