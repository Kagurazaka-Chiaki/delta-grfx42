#include "math/linalg.hpp"
#include "math/matrix.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstddef>
#include <limits>

namespace delta::grfx::math {
    namespace {

        template<class T>
        struct SvdTolerance {
            T residual;
            T orthogonality;
            T singular_values;
            T jacobi_columns;
            T relation;
        };

        template<std::size_t Dimension>
        [[nodiscard]] Mat<core::f64, Dimension, Dimension> makeUnsortedDiagonal() noexcept {
            Vec<core::f64, Dimension> values{};
            for (std::size_t index = 0; index < Dimension; ++index) {
                values[index] = static_cast<core::f64>((index * 3 + 1) % Dimension + 1);
            }
            return diagonal(values);
        }

        template<std::size_t Dimension>
        [[nodiscard]] Mat<core::f64, Dimension, Dimension> makeDenseMatrix() noexcept {
            Mat<core::f64, Dimension, Dimension> result{};
            for (std::size_t row = 0; row < Dimension; ++row) {
                for (std::size_t col = 0; col < Dimension; ++col) {
                    core::f64 const sign = (row + col) % 2 == 0 ? 1.0 : -1.0;
                    result(row, col)     = sign * 0.075 * static_cast<core::f64>((row + 1) * (col + 2));
                    if (row == col) {
                        result(row, col) += static_cast<core::f64>(Dimension + row + 2);
                    }
                }
            }
            return result;
        }

        template<std::size_t Dimension>
        [[nodiscard]] Mat<core::f64, Dimension, Dimension> makeRankDeficientMatrix() noexcept {
            Mat<core::f64, Dimension, Dimension> result{};
            for (std::size_t index = 0; index + 1 < Dimension; ++index) {
                result(index, index) = static_cast<core::f64>(Dimension - index);
            }
            return result;
        }

        template<std::size_t Dimension>
        [[nodiscard]] Mat<core::f64, Dimension, Dimension> makeNegativeDeterminantMatrix() noexcept {
            Mat<core::f64, Dimension, Dimension> result{};
            for (std::size_t index = 0; index < Dimension; ++index) {
                result(index, index) = static_cast<core::f64>(index + 2);
            }
            result(0, 0) = -result(0, 0);
            return result;
        }

        template<std::size_t Dimension>
        [[nodiscard]] Mat<core::f64, Dimension, Dimension> makeShearMatrix() noexcept {
            Mat<core::f64, Dimension, Dimension> result = Mat<core::f64, Dimension, Dimension>::identity();
            for (std::size_t row = 0; row + 1 < Dimension; ++row) {
                result(row, row + 1) = 0.25 / static_cast<core::f64>(row + 1);
            }
            if constexpr (Dimension > 2) {
                result(0, Dimension - 1) = -0.125;
            }
            return result;
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] T maxAbsElement(Mat<T, Dimension, Dimension> value) noexcept {
            T result{};
            for (std::size_t row = 0; row < Dimension; ++row) {
                for (std::size_t col = 0; col < Dimension; ++col) {
                    result = maximum(result, abs(value(row, col)));
                }
            }
            return result;
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] T relativeMatrixError(Mat<T, Dimension, Dimension> actual, Mat<T, Dimension, Dimension> expected) noexcept {
            T const denominator = maximum(stableFrobeniusNorm(expected), std::numeric_limits<T>::min());
            return stableFrobeniusNorm(actual - expected) / denominator;
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] T relativeVectorError(Vec<T, Dimension> actual, Vec<T, Dimension> expected) noexcept {
            T const denominator = maximum(stableLength(expected), std::numeric_limits<T>::min());
            return stableLength(actual - expected) / denominator;
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] bool isFinite(Mat<T, Dimension, Dimension> value) noexcept {
            for (std::size_t row = 0; row < Dimension; ++row) {
                for (std::size_t col = 0; col < Dimension; ++col) {
                    if (!std::isfinite(value(row, col))) {
                        return false;
                    }
                }
            }
            return true;
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] bool isFinite(Vec<T, Dimension> value) noexcept {
            for (std::size_t index = 0; index < Dimension; ++index) {
                if (!std::isfinite(value[index])) {
                    return false;
                }
            }
            return true;
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] Vec<T, Dimension> column(Mat<T, Dimension, Dimension> value, std::size_t col) noexcept {
            Vec<T, Dimension> result{};
            for (std::size_t row = 0; row < Dimension; ++row) {
                result[row] = value(row, col);
            }
            return result;
        }

        template<class T, std::size_t Dimension>
        void rotateColumns(Mat<T, Dimension, Dimension> &value, std::size_t lhs, std::size_t rhs, T angle) noexcept {
            T const c = std::cos(angle);
            T const s = std::sin(angle);
            for (std::size_t row = 0; row < Dimension; ++row) {
                T const lhs_value = value(row, lhs);
                T const rhs_value = value(row, rhs);
                value(row, lhs)   = c * lhs_value - s * rhs_value;
                value(row, rhs)   = s * lhs_value + c * rhs_value;
            }
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] Mat<T, Dimension, Dimension> makeOrthogonal(T seed) noexcept {
            Mat<T, Dimension, Dimension> result = Mat<T, Dimension, Dimension>::identity();
            for (std::size_t lhs = 0; lhs + 1 < Dimension; ++lhs) {
                for (std::size_t rhs = lhs + 1; rhs < Dimension; ++rhs) {
                    T const angle = seed * static_cast<T>((lhs + 1) * (rhs + 2)) / static_cast<T>(Dimension + 3);
                    rotateColumns(result, lhs, rhs, angle);
                }
            }
            return result;
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] Mat<T, Dimension, Dimension> makeFromKnownSvd(Vec<T, Dimension> singular_values, T left_seed, T right_seed) noexcept {
            Mat<T, Dimension, Dimension> const left  = makeOrthogonal<T, Dimension>(left_seed);
            Mat<T, Dimension, Dimension> const right = makeOrthogonal<T, Dimension>(right_seed);
            return left * diagonal(singular_values) * transpose(right);
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] T orthogonalityError(Mat<T, Dimension, Dimension> value) noexcept {
            return stableFrobeniusNorm(transpose(value) * value - Mat<T, Dimension, Dimension>::identity());
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] Mat<T, Dimension, Dimension> reconstruct(Svd<T, Dimension> const &decomposition) noexcept {
            return decomposition.u * singularValueMatrix(decomposition) * decomposition.v_t;
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] T residualError(Mat<T, Dimension, Dimension> value, Svd<T, Dimension> const &decomposition) noexcept {
            return relativeMatrixError(reconstruct(decomposition), value);
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] T singularVectorRelationError(Mat<T, Dimension, Dimension> value, Svd<T, Dimension> const &decomposition) noexcept {
            Mat<T, Dimension, Dimension> const right_vectors = transpose(decomposition.v_t);
            T                                  max_error{};
            T const                            denominator = maximum(stableFrobeniusNorm(value), std::numeric_limits<T>::min());
            for (std::size_t col = 0; col < Dimension; ++col) {
                Vec<T, Dimension> const relation =
                    value * column(right_vectors, col) - decomposition.singular_values[col] * column(decomposition.u, col);
                max_error = maximum(max_error, stableLength(relation) / denominator);
            }
            return max_error;
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] T jacobiColumnOrthogonalityError(Mat<T, Dimension, Dimension> value, Svd<T, Dimension> const &decomposition) noexcept {
            T const input_scale = maxAbsElement(value);
            if (input_scale == T{0}) {
                return T{0};
            }

            Mat<T, Dimension, Dimension> const right_vectors = transpose(decomposition.v_t);
            Mat<T, Dimension, Dimension> const working       = (value / input_scale) * right_vectors;
            T const                            sigma_cutoff  = T{10} * std::sqrt(kEpsilonV<T>) * decomposition.singular_values[0];

            T max_error{};
            for (std::size_t lhs = 0; lhs + 1 < Dimension; ++lhs) {
                if (decomposition.singular_values[lhs] <= sigma_cutoff) {
                    continue;
                }

                for (std::size_t rhs = lhs + 1; rhs < Dimension; ++rhs) {
                    if (decomposition.singular_values[rhs] <= sigma_cutoff) {
                        continue;
                    }

                    Vec<T, Dimension> const lhs_column = column(working, lhs);
                    Vec<T, Dimension> const rhs_column = column(working, rhs);
                    T const                 denominator =
                        maximum(stableLength(lhs_column) * stableLength(rhs_column), std::numeric_limits<T>::min());
                    max_error = maximum(max_error, abs(dot(lhs_column, rhs_column)) / denominator);
                }
            }
            return max_error;
        }

        template<class T, std::size_t Dimension>
        void checkSvdInvariants(
            Mat<T, Dimension, Dimension> value,
            SvdTolerance<T>              tolerance,
            Vec<T, Dimension>            expected_singular_values = {}
        ) {
            Svd<T, Dimension> const decomposition = svd(value);

            for (std::size_t index = 0; index + 1 < Dimension; ++index) {
                CHECK(decomposition.singular_values[index] + tolerance.singular_values >= decomposition.singular_values[index + 1]);
            }
            for (std::size_t index = 0; index < Dimension; ++index) {
                CHECK(decomposition.singular_values[index] >= -tolerance.singular_values);
            }

            CHECK(isFinite(decomposition.u));
            CHECK(isFinite(decomposition.singular_values));
            CHECK(isFinite(decomposition.v_t));
            CHECK(residualError(value, decomposition) < tolerance.residual);
            CHECK(orthogonalityError(decomposition.u) < tolerance.orthogonality);
            CHECK(orthogonalityError(transpose(decomposition.v_t)) < tolerance.orthogonality);
            CHECK(singularVectorRelationError(value, decomposition) < tolerance.relation);
            CHECK(jacobiColumnOrthogonalityError(value, decomposition) < tolerance.jacobi_columns);

            if (stableLength(expected_singular_values) > T{0}) {
                CHECK(relativeVectorError(decomposition.singular_values, expected_singular_values) < tolerance.singular_values);
            }
        }

        template<std::size_t Dimension>
        void checkSvd(Mat<core::f64, Dimension, Dimension> value, std::size_t expected_rank, core::f64 epsilon = 1.0e-8) {
            checkSvdInvariants(
                value,
                SvdTolerance<core::f64>{
                    .residual        = epsilon,
                    .orthogonality   = epsilon,
                    .singular_values = epsilon,
                    .jacobi_columns  = epsilon,
                    .relation        = epsilon,
                }
            );
            CHECK(rank(svd(value)) == expected_rank);
            CHECK(rank(value) == expected_rank);
        }

        template<std::size_t Dimension>
        void checkDimensionSvd(core::f64 epsilon = 1.0e-8) {
            checkSvd(makeUnsortedDiagonal<Dimension>(), Dimension, epsilon);
            checkSvd(makeDenseMatrix<Dimension>(), Dimension, epsilon);
            checkSvd(makeRankDeficientMatrix<Dimension>(), Dimension - 1, epsilon);
            checkSvd(makeNegativeDeterminantMatrix<Dimension>(), Dimension, epsilon);
            checkSvd(makeShearMatrix<Dimension>(), Dimension, epsilon);
        }

        TEST_CASE("svd decomposes fixed dimension square matrices") {
            checkDimensionSvd<2>(1.0e-9);
            checkDimensionSvd<3>(1.0e-9);
            checkDimensionSvd<4>(1.0e-8);
            checkDimensionSvd<5>(1.0e-8);
            checkDimensionSvd<6>(1.0e-8);
        }

        TEST_CASE("svd keeps the existing mat3x3 sorted diagonal behavior") {
            Mat3x3d const value = diagonal(Vec3d{2.0, 4.0, 3.0});

            Svd3x3<core::f64> const decomposition = svd(value);

            CHECK(isNearlyEqual(decomposition.singular_values, Vec3d{4.0, 3.0, 2.0}, 1.0e-10));
            CHECK(rank(decomposition) == 3);
            CHECK(orthogonalityError(decomposition.u) < 1.0e-10);
            CHECK(orthogonalityError(transpose(decomposition.v_t)) < 1.0e-10);
            CHECK(isNearlyEqual(reconstruct(decomposition), value, 1.0e-10));
        }

        TEST_CASE("svd keeps the existing mat3x3 negative determinant behavior") {
            Mat3x3d const value = {
                {-2.0, 0.0, 0.0},
                { 0.0, 3.0, 0.0},
                { 0.0, 0.0, 4.0},
            };

            Svd3x3<core::f64> const decomposition = svd(value);

            CHECK(isNearlyEqual(decomposition.singular_values, Vec3d{4.0, 3.0, 2.0}, 1.0e-10));
            CHECK(determinant(value) < 0.0);
            CHECK(isNearlyEqual(determinant(reconstruct(decomposition)), determinant(value), 1.0e-10));
            CHECK(isNearlyEqual(reconstruct(decomposition), value, 1.0e-10));
        }

        TEST_CASE("svd handles constructed repeated and near singular spectra") {
            SvdTolerance<core::f64> const tolerance{
                .residual        = 1.0e-8,
                .orthogonality   = 1.0e-8,
                .singular_values = 1.0e-8,
                .jacobi_columns  = 1.0e-8,
                .relation        = 1.0e-8,
            };

            checkSvdInvariants(makeFromKnownSvd(Vec3d{3.0, 2.0, 1.0}, 0.37, -0.51), tolerance, Vec3d{3.0, 2.0, 1.0});
            checkSvdInvariants(makeFromKnownSvd(Vec3d{1.0, 1.0, 1.0}, 0.37, -0.51), tolerance, Vec3d{1.0, 1.0, 1.0});
            checkSvdInvariants(makeFromKnownSvd(Vec3d{5.0, 5.0, 1.0}, 0.37, -0.51), tolerance, Vec3d{5.0, 5.0, 1.0});
            checkSvdInvariants(makeFromKnownSvd(Vec3d{1.0, 1.0e-3, 1.0e-6}, 0.37, -0.51), tolerance, Vec3d{1.0, 1.0e-3, 1.0e-6});
            checkSvdInvariants(makeFromKnownSvd(Vec3d{1.0, 1.0, 0.0}, 0.37, -0.51), tolerance, Vec3d{1.0, 1.0, 0.0});
            checkSvdInvariants(makeFromKnownSvd(Vec3d{1.0, 0.0, 0.0}, 0.37, -0.51), tolerance, Vec3d{1.0, 0.0, 0.0});
            checkSvdInvariants(Mat3x3d::zero(), tolerance);
        }

        TEST_CASE("svd handles large and tiny input scales") {
            Mat3x3 const                  base_f32 = makeFromKnownSvd(Vec3{3.0F, 1.0F, 0.25F}, 0.31F, -0.63F);
            SvdTolerance<core::f32> const f32_tolerance{
                .residual        = 1.0e-3F,
                .orthogonality   = 1.0e-4F,
                .singular_values = 1.0e-3F,
                .jacobi_columns  = 1.0e-4F,
                .relation        = 1.0e-3F,
            };
            checkSvdInvariants(1.0e-20F * base_f32, f32_tolerance, Vec3{3.0e-20F, 1.0e-20F, 0.25e-20F});
            checkSvdInvariants(1.0e-10F * base_f32, f32_tolerance, Vec3{3.0e-10F, 1.0e-10F, 0.25e-10F});
            checkSvdInvariants(base_f32, f32_tolerance, Vec3{3.0F, 1.0F, 0.25F});
            checkSvdInvariants(1.0e10F * base_f32, f32_tolerance, Vec3{3.0e10F, 1.0e10F, 0.25e10F});
            checkSvdInvariants(1.0e20F * base_f32, f32_tolerance, Vec3{3.0e20F, 1.0e20F, 0.25e20F});

            Mat3x3d const                 base_f64 = makeFromKnownSvd(Vec3d{3.0, 1.0, 0.25}, 0.31, -0.63);
            SvdTolerance<core::f64> const f64_tolerance{
                .residual        = 1.0e-9,
                .orthogonality   = 1.0e-10,
                .singular_values = 1.0e-9,
                .jacobi_columns  = 1.0e-10,
                .relation        = 1.0e-9,
            };
            checkSvdInvariants(1.0e-200 * base_f64, f64_tolerance, Vec3d{3.0e-200, 1.0e-200, 0.25e-200});
            checkSvdInvariants(1.0e-100 * base_f64, f64_tolerance, Vec3d{3.0e-100, 1.0e-100, 0.25e-100});
            checkSvdInvariants(base_f64, f64_tolerance, Vec3d{3.0, 1.0, 0.25});
            checkSvdInvariants(1.0e100 * base_f64, f64_tolerance, Vec3d{3.0e100, 1.0e100, 0.25e100});
            checkSvdInvariants(1.0e200 * base_f64, f64_tolerance, Vec3d{3.0e200, 1.0e200, 0.25e200});
        }

        TEST_CASE("svd singular values are invariant under orthogonal transforms") {
            Vec3d const   singular_values{4.0, 2.0, 0.5};
            Mat3x3d const value       = makeFromKnownSvd(singular_values, 0.17, 0.43);
            Mat3x3d const transformed = makeOrthogonal<core::f64, 3>(-0.73) * value * makeOrthogonal<core::f64, 3>(0.91);

            Svd3x3<core::f64> const decomposition             = svd(value);
            Svd3x3<core::f64> const transformed_decomposition = svd(transformed);

            CHECK(relativeVectorError(decomposition.singular_values, singular_values) < 1.0e-10);
            CHECK(relativeVectorError(transformed_decomposition.singular_values, singular_values) < 1.0e-10);
        }

    } // namespace
} // namespace delta::grfx::math
