#include "math/linalg.hpp"
#include "math/matrix.hpp"
#include "math/vector.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstddef>
#include <limits>

namespace delta::grfx::math {
    namespace {

        template<class T, std::size_t Dimension>
        struct PolarTolerance {
            T reconstruction;
            T orthogonality;
            T symmetry;
            T singular_values;
        };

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
        [[nodiscard]] T orthogonalityError(Mat<T, Dimension, Dimension> value) noexcept {
            return stableFrobeniusNorm(transpose(value) * value - Mat<T, Dimension, Dimension>::identity());
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] T symmetryError(Mat<T, Dimension, Dimension> value) noexcept {
            T const denominator = maximum(stableFrobeniusNorm(value), std::numeric_limits<T>::min());
            return stableFrobeniusNorm(value - transpose(value)) / denominator;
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
                    T const angle = seed * static_cast<T>((lhs + 2) * (rhs + 1)) / static_cast<T>(Dimension + 2);
                    rotateColumns(result, lhs, rhs, angle);
                }
            }
            return result;
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] Mat<T, Dimension, Dimension> makeDenseMatrix() noexcept {
            Mat<T, Dimension, Dimension> result{};
            for (std::size_t row = 0; row < Dimension; ++row) {
                for (std::size_t col = 0; col < Dimension; ++col) {
                    T const sign     = (row + col) % 2 == 0 ? T{1} : T{-1};
                    result(row, col) = sign * T{0.125} * static_cast<T>((row + 1) * (col + 3));
                    if (row == col) {
                        result(row, col) += static_cast<T>(Dimension + row + 1);
                    }
                }
            }
            return result;
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] Mat<T, Dimension, Dimension> makeRankDeficientMatrix() noexcept {
            Vec<T, Dimension> singular_values{};
            for (std::size_t index = 0; index + 1 < Dimension; ++index) {
                singular_values[index] = static_cast<T>(Dimension - index);
            }

            Mat<T, Dimension, Dimension> const left  = makeOrthogonal<T, Dimension>(T{0.41});
            Mat<T, Dimension, Dimension> const right = makeOrthogonal<T, Dimension>(T{-0.67});
            return left * diagonal(singular_values) * transpose(right);
        }

        template<class T, std::size_t Dimension>
        void checkPositiveSemidefiniteSamples(Mat<T, Dimension, Dimension> value, T tolerance) {
            T const scale = maximum(T{1}, stableFrobeniusNorm(value));
            for (std::size_t axis = 0; axis < Dimension; ++axis) {
                Vec<T, Dimension> sample{};
                sample[axis] = T{1};
                CHECK(dot(sample, value * sample) >= -tolerance * scale);
            }

            Vec<T, Dimension> mixed{};
            for (std::size_t index = 0; index < Dimension; ++index) {
                mixed[index] = static_cast<T>(index + 1);
            }
            CHECK(dot(mixed, value * mixed) >= -tolerance * scale * normSquared(mixed));
        }

        template<class T, std::size_t Dimension>
        void checkRightPolar(Mat<T, Dimension, Dimension> value, PolarTolerance<T, Dimension> tolerance) {
            PolarDecomposition<T, Dimension> const decomposition = polarDecomposition(value);

            CHECK(isFinite(decomposition.orthogonal));
            CHECK(isFinite(decomposition.symmetric));
            CHECK(relativeMatrixError(decomposition.orthogonal * decomposition.symmetric, value) < tolerance.reconstruction);
            CHECK(orthogonalityError(decomposition.orthogonal) < tolerance.orthogonality);
            CHECK(symmetryError(decomposition.symmetric) < tolerance.symmetry);
            checkPositiveSemidefiniteSamples(decomposition.symmetric, tolerance.symmetry);

            Svd<T, Dimension> const original_svd  = svd(value);
            Svd<T, Dimension> const symmetric_svd = svd(decomposition.symmetric);
            CHECK(relativeVectorError(symmetric_svd.singular_values, original_svd.singular_values) < tolerance.singular_values);
        }

        template<std::size_t Dimension>
        void checkDimensionPolar(core::f64 epsilon) {
            PolarTolerance<core::f64, Dimension> const tolerance{
                .reconstruction  = epsilon,
                .orthogonality   = epsilon,
                .symmetry        = epsilon,
                .singular_values = epsilon,
            };

            checkRightPolar(makeDenseMatrix<core::f64, Dimension>(), tolerance);
            checkRightPolar(makeRankDeficientMatrix<core::f64, Dimension>(), tolerance);
        }

        TEST_CASE("polar decomposition reconstructs fixed dimension square matrices") {
            checkDimensionPolar<2>(1.0e-9);
            checkDimensionPolar<3>(1.0e-9);
            checkDimensionPolar<4>(1.0e-8);
            checkDimensionPolar<5>(1.0e-8);
            checkDimensionPolar<6>(1.0e-8);
        }

        TEST_CASE("polar decomposition preserves pure rotation and positive diagonal factors") {
            Mat3x3d const             rotation       = makeOrthogonal<core::f64, 3>(0.73);
            Polar3x3<core::f64> const rotation_polar = polarDecomposition(rotation);

            CHECK(relativeMatrixError(rotation_polar.orthogonal, rotation) < 1.0e-10);
            CHECK(relativeMatrixError(rotation_polar.symmetric, Mat3x3d::identity()) < 1.0e-10);

            Mat3x3d const             positive_diagonal = diagonal(Vec3d{2.0, 3.0, 5.0});
            Polar3x3<core::f64> const diagonal_polar    = polarDecomposition(positive_diagonal);

            CHECK(relativeMatrixError(diagonal_polar.orthogonal, Mat3x3d::identity()) < 1.0e-10);
            CHECK(relativeMatrixError(diagonal_polar.symmetric, positive_diagonal) < 1.0e-10);
        }

        TEST_CASE("polar decomposition keeps reflection sign in the orthogonal factor") {
            Mat3x3d const value = {
                {-2.0, 0.0, 0.0},
                { 0.0, 3.0, 0.0},
                { 0.0, 0.0, 4.0},
            };

            Polar3x3<core::f64> const decomposition = polarDecomposition(value);

            CHECK(determinant(value) < 0.0);
            CHECK(determinant(decomposition.orthogonal) < 0.0);
            CHECK(relativeMatrixError(decomposition.orthogonal * decomposition.symmetric, value) < 1.0e-10);
            CHECK(orthogonalityError(decomposition.orthogonal) < 1.0e-10);
            CHECK(symmetryError(decomposition.symmetric) < 1.0e-10);
        }

        TEST_CASE("polar decomposition handles large finite scales") {
            Mat3x3d const value = 1.0e200 * makeDenseMatrix<core::f64, 3>();

            Polar3x3<core::f64> const decomposition = polarDecomposition(value);

            CHECK(isFinite(decomposition.orthogonal));
            CHECK(isFinite(decomposition.symmetric));
            CHECK(relativeMatrixError(decomposition.orthogonal * decomposition.symmetric, value) < 1.0e-9);
            CHECK(orthogonalityError(decomposition.orthogonal) < 1.0e-10);
            CHECK(symmetryError(decomposition.symmetric) < 1.0e-10);
        }

    } // namespace
} // namespace delta::grfx::math
