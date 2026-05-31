#include "math/complex.hpp"
#include "math/lie.hpp"
#include "math/linalg.hpp"
#include "math/matrix.hpp"
#include "math/quaternion.hpp"
#include "math/transform.hpp"
#include "math/vector.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

namespace delta::grfx::math {
    namespace {

        template<class T, std::size_t Rows, std::size_t Cols>
        [[nodiscard]] T relativeMatrixError(Mat<T, Rows, Cols> actual, Mat<T, Rows, Cols> expected) noexcept {
            T const denominator = maximum(stableFrobeniusNorm(expected), std::numeric_limits<T>::min());
            return stableFrobeniusNorm(actual - expected) / denominator;
        }

        template<class T>
        [[nodiscard]] T relativeScalarError(T actual, T expected) noexcept {
            T const denominator = maximum(abs(expected), std::numeric_limits<T>::min());
            return abs(actual - expected) / denominator;
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] Mat<T, Dimension, Dimension> svdReconstruct(Svd<T, Dimension> const &decomposition) noexcept {
            return decomposition.u * singularValueMatrix(decomposition) * decomposition.v_t;
        }

        template<class T, std::size_t Dimension>
        [[nodiscard]] T orthogonalityError(Mat<T, Dimension, Dimension> value) noexcept {
            return stableFrobeniusNorm(transpose(value) * value - Mat<T, Dimension, Dimension>::identity());
        }

        TEST_CASE("hard scalar constants and floating classification are coherent") {
            CHECK(isFinite(1.0F));
            CHECK_FALSE(isFinite(kInfinity));
            CHECK_FALSE(isFinite(kQuietNaN));
            CHECK(isInf(kInfinity));
            CHECK_FALSE(isInf(kQuietNaN));
            CHECK(isNaN(kQuietNaN));
            CHECK_FALSE(isNaN(kInfinity));
            CHECK(kMaxFinite == kMaxFiniteV<Scalar>);
            CHECK(kLowestFinite == kLowestFiniteV<Scalar>);
            CHECK(kMinPositiveNormal == kMinPositiveNormalV<Scalar>);
        }

        TEST_CASE("hard vector invariants survive common edge cases") {
            Vec3d const lhs{1.0, -2.0, 3.0};
            Vec3d const rhs{-4.0, 5.0, 6.0};
            Vec3d const unit = normalized(lhs);
            Vec3d const axis = cross(lhs, rhs);

            CHECK(isNearlyEqual(dot(lhs, rhs), dot(rhs, lhs), 1.0e-12));
            CHECK(normSquared(lhs) >= 0.0);
            CHECK(isNearlyEqual(length(unit), 1.0, 1.0e-12));
            CHECK(isNearlyEqual(dot(axis, lhs), 0.0, 1.0e-12));
            CHECK(isNearlyEqual(dot(axis, rhs), 0.0, 1.0e-12));
            CHECK(normalized(Vec3d{}) == Vec3d{});

            CHECK(isFinite(Vec3d{1.0, 2.0, 3.0}));
            CHECK_FALSE(isFinite(Vec3d{1.0, kInfinityV<core::f64>, 3.0}));
            CHECK(isInf(Vec3d{1.0, kInfinityV<core::f64>, 3.0}));
            CHECK(isNaN(Vec3d{1.0, kQuietNaNV<core::f64>, 3.0}));
        }

        TEST_CASE("hard stable and safe norm APIs handle extreme finite values") {
            Vec3d const large_vector{1.0e200, -1.0e200, 1.0e200};
            Vec3d const tiny_vector{1.0e-200, -1.0e-200, 1.0e-200};

            CHECK(isInf(normSquared(large_vector)));
            CHECK(isFinite(stableLength(large_vector)));
            CHECK(relativeScalarError(stableLength(large_vector), std::sqrt(3.0) * 1.0e200) < 1.0e-12);
            CHECK(stableLength(tiny_vector) > 0.0);
            CHECK(relativeScalarError(stableLength(tiny_vector), std::sqrt(3.0) * 1.0e-200) < 1.0e-12);
            CHECK(isNearlyEqual(stableLength(stableNormalized(large_vector)), 1.0, 1.0e-12));
            CHECK(isNearlyEqual(stableNorm(large_vector, 0), 1.0e200, 1.0e188));

            std::optional<core::f64> const safe_large_length = safeLength(large_vector);
            CHECK(safe_large_length.has_value());
            if (safe_large_length.has_value()) {
                CHECK(relativeScalarError(*safe_large_length, std::sqrt(3.0) * 1.0e200) < 1.0e-12);
            }
            CHECK_FALSE(safeLength(Vec3d{1.0, kInfinityV<core::f64>, 0.0}).has_value());
            CHECK_FALSE(safeNorm(large_vector, -1).has_value());
            CHECK_FALSE(safeNormalized(Vec3d{}).has_value());
            CHECK_FALSE(safeNormalized(Vec3d{1.0, kQuietNaNV<core::f64>, 0.0}).has_value());

            Mat3x3d const large_matrix = {
                { 1.0e200, -2.0e200,  3.0e200},
                {-4.0e200,  5.0e200, -6.0e200},
                { 7.0e200, -8.0e200,  9.0e200},
            };
            CHECK(isFinite(stableFrobeniusNorm(large_matrix)));
            CHECK(relativeScalarError(stableFrobeniusNorm(large_matrix), std::sqrt(285.0) * 1.0e200) < 1.0e-12);
            CHECK(safeFrobeniusNorm(large_matrix).has_value());

            Mat3x3d polluted_matrix = large_matrix;
            polluted_matrix(0, 0)   = kInfinityV<core::f64>;
            CHECK_FALSE(safeFrobeniusNorm(polluted_matrix).has_value());

            Complexd const large_complex{3.0e200, -4.0e200};
            CHECK(isFinite(stableModulus(large_complex)));
            CHECK(relativeScalarError(stableModulus(large_complex), 5.0e200) < 1.0e-12);
            CHECK(safeModulus(large_complex).has_value());
            CHECK_FALSE(safeModulus(Complexd{kQuietNaNV<core::f64>, 1.0}).has_value());
            CHECK_FALSE(safeNormalized(Complexd::zero()).has_value());

            Quatd const large_quat{1.0e200, -2.0e200, 3.0e200, -4.0e200};
            CHECK(isFinite(stableLength(large_quat)));
            CHECK(relativeScalarError(stableLength(large_quat), std::sqrt(30.0) * 1.0e200) < 1.0e-12);
            CHECK(safeLength(large_quat).has_value());
            CHECK_FALSE(safeLength(Quatd{1.0, 0.0, kInfinityV<core::f64>, 0.0}).has_value());
            CHECK_FALSE(safeNormalized(Quatd::zero()).has_value());
        }

        TEST_CASE("hard matrix invariants cover inverse determinant transpose and diagonal") {
            Mat3x3d const value = {
                { 2.0, -1.0,  0.5},
                { 0.0,  3.0, -2.0},
                {-1.0,  4.0,  1.0},
            };
            Mat3x3d const other = {
                {1.5, 0.0, 2.0},
                {0.5, 2.0, 0.0},
                {0.0, 1.0, 1.0},
            };
            Vec3d const value_diagonal = diagonal(value);

            CHECK(isNearlyEqual(transpose(transpose(value)), value, 1.0e-12));
            CHECK(isNearlyEqual(Mat3x3d::identity() * value, value, 1.0e-12));
            CHECK(diagonal(diagonal(value_diagonal)) == value_diagonal);
            CHECK(isNearlyEqual(determinant(value * other), determinant(value) * determinant(other), 1.0e-10));

            std::optional<Mat3x3d> const inverted = inverse(value);
            CHECK(inverted.has_value());
            if (inverted.has_value()) {
                CHECK(relativeMatrixError(value * *inverted, Mat3x3d::identity()) < 1.0e-10);
            }

            Mat3x3d polluted = value;
            polluted(1, 2)   = kQuietNaNV<core::f64>;
            CHECK_FALSE(isFinite(polluted));
            CHECK(isNaN(polluted));
        }

        TEST_CASE("hard complex invariants cover conjugates normalization and classification") {
            Complexd const value{3.0, -4.0};
            Complexd const product = value * conjugate(value);
            Complexd const unit    = normalized(value);

            CHECK(isNearlyEqual(product, Complexd{modulusSquared(value), 0.0}, 1.0e-12));
            CHECK(isNearlyEqual(modulus(unit), 1.0, 1.0e-12));
            CHECK(isFinite(value));
            CHECK_FALSE(isFinite(Complexd{kInfinityV<core::f64>, 1.0}));
            CHECK(isInf(Complexd{kInfinityV<core::f64>, 1.0}));
            CHECK(isNaN(Complexd{1.0, kQuietNaNV<core::f64>}));
        }

        TEST_CASE("hard overflow behavior remains IEEE and detectable") {
            core::f64 const large = kMaxFiniteV<core::f64>;

            core::f64 const scalar_overflow = large * 2.0;
            CHECK_FALSE(isFinite(scalar_overflow));
            CHECK(isInf(scalar_overflow));
            CHECK(isNaN(scalar_overflow - scalar_overflow));

            Vec3d const vector_overflow = Vec3d{large / 2.0, -large / 2.0, 1.0} * 4.0;
            CHECK_FALSE(isFinite(vector_overflow));
            CHECK(isInf(vector_overflow));
            CHECK(isNaN(vector_overflow + -vector_overflow));
            CHECK(isInf(dot(Vec2d{large, 1.0}, Vec2d{2.0, 1.0})));

            Mat2x2d const matrix_overflow = Mat2x2d{
                                                {large / 2.0, 0.0},
                                                {        0.0, 1.0},
            } *
                                            4.0;
            CHECK_FALSE(isFinite(matrix_overflow));
            CHECK(isInf(matrix_overflow));
            CHECK(isNaN(matrix_overflow + -matrix_overflow));

            Complexd const complex_overflow = Complexd{large / 2.0, 1.0} * 4.0;
            CHECK_FALSE(isFinite(complex_overflow));
            CHECK(isInf(complex_overflow));
            CHECK(isNaN(complex_overflow + -complex_overflow));

            Quatd const quat_overflow = Quatd{large / 2.0, 0.0, 1.0, -1.0} * 4.0;
            CHECK_FALSE(isFinite(quat_overflow));
            CHECK(isInf(quat_overflow));
            CHECK(isNaN(quat_overflow + -quat_overflow));
        }

        TEST_CASE("hard quaternion invariants cover inverse rotation and matrix form") {
            Quatd const   quat        = fromAxisAngle(Vec3d{1.0, 2.0, -1.0}, 0.73);
            Quatd const   unit        = normalized(Quatd{2.0, -1.0, 0.5, 3.0});
            Vec3d const   vector      = {3.0, -2.0, 0.5};
            Mat3x3d const rotation    = toMat3(quat);
            Quatd const   identityish = quat * inverse(quat);

            CHECK(isNearlyEqual(length(unit), 1.0, 1.0e-12));
            CHECK(isNearlyEqual(identityish, Quatd::identity(), 1.0e-12));
            CHECK(isNearlyEqual(length(rotate(quat, vector)), length(vector), 1.0e-12));
            CHECK(orthogonalityError(rotation) < 1.0e-12);
            CHECK(isNearlyEqual(determinant(rotation), 1.0, 1.0e-12));

            CHECK_FALSE(isFinite(Quatd{1.0, kInfinityV<core::f64>, 0.0, 0.0}));
            CHECK(isInf(Quatd{1.0, kInfinityV<core::f64>, 0.0, 0.0}));
            CHECK(isNaN(Quatd{1.0, 0.0, kQuietNaNV<core::f64>, 0.0}));
        }

        TEST_CASE("hard SO3 and SE3 invariants cover group composition and transforms") {
            Vec3d const   tangent{0.3, -0.2, 0.4};
            SO3d const    rotation        = SO3d::exp(tangent);
            Mat3x3d const rotation_matrix = rotation.toMat3();

            CHECK(isNearlyEqual(SO3d::exp(rotation.log()), rotation, 1.0e-12));
            CHECK(isNearlyEqual(rotation * rotation.inverse(), SO3d::identity(), 1.0e-12));
            CHECK(orthogonalityError(rotation_matrix) < 1.0e-12);
            CHECK(isNearlyEqual(determinant(rotation_matrix), 1.0, 1.0e-12));

            SE3d::TangentType const se3_tangent{0.1, -0.2, 0.3, 2.0, -1.0, 0.5};
            SE3d const              transform = SE3d::exp(se3_tangent);
            Vec3d const             point{1.0, 2.0, 3.0};
            Vec3d const             vector{1.0, 2.0, 3.0};

            CHECK(isNearlyEqual(SE3d::exp(transform.log()), transform, 1.0e-10));
            CHECK(isNearlyEqual(transform * transform.inverse(), SE3d::identity(), 1.0e-10));
            CHECK(isNearlyEqual(transform.transformPoint(point), transform.transformVector(vector) + transform.translation(), 1.0e-12));
            CHECK(isFinite(transform));
        }

        TEST_CASE("hard linalg invariants cover SVD Householder and rank") {
            Mat3x3d const value = {
                { 3.0,  1.0, -2.0},
                { 0.5, -4.0,  2.0},
                {-1.0, 0.25,  5.0},
            };
            Svd3x3<core::f64> const   decomposition = svd(value);
            Polar3x3<core::f64> const polar         = polarDecomposition(value);
            TrsDecompositiond const   trs{
                .translation = {1.0, -2.0, 3.0},
                .rotation    = SO3d::fromAxisAngle(Vec3d{0.0,  1.0, 0.0},
                  0.5),
                .scale       = {2.0, -3.0, 4.0},
            };
            Mat4x4d const                          trs_matrix      = composeTrs(trs);
            std::optional<Affine3d> const          affine          = tryAffineFromMat4(trs_matrix);
            std::optional<TrsDecompositiond> const exact_trs       = tryDecomposeTrsExact(trs_matrix, 1.0e-12);
            std::optional<TrsProjectiond> const    projected_shear = projectAffineToTrsPolar(
                Affine3d{
                    .linear = {
                               {1.0, 0.3, 0.0},
                               {0.0, 1.0, 0.2},
                               {0.0, 0.0, 1.0},
                               },
                    .translation = {},
            },
                1.0e-12
            );

            CHECK(relativeMatrixError(svdReconstruct(decomposition), value) < 1.0e-10);
            CHECK(orthogonalityError(decomposition.u) < 1.0e-10);
            CHECK(orthogonalityError(transpose(decomposition.v_t)) < 1.0e-10);
            CHECK(decomposition.singular_values[0] >= decomposition.singular_values[1]);
            CHECK(decomposition.singular_values[1] >= decomposition.singular_values[2]);
            CHECK(rank(value) == 3);
            CHECK(relativeMatrixError(polar.orthogonal * polar.symmetric, value) < 1.0e-10);
            CHECK(orthogonalityError(polar.orthogonal) < 1.0e-10);
            CHECK(relativeMatrixError(transpose(polar.symmetric), polar.symmetric) < 1.0e-10);
            CHECK(affine.has_value());
            CHECK(exact_trs.has_value());
            if (exact_trs.has_value()) {
                CHECK(relativeMatrixError(composeTrs(*exact_trs), trs_matrix) < 1.0e-10);
                CHECK(isNearlyEqual(determinant(exact_trs->rotation.toMat3()), 1.0, 1.0e-10));
            }
            CHECK(projected_shear.has_value());
            if (projected_shear.has_value()) {
                CHECK(projected_shear->shear_error > 1.0e-3);
                CHECK(projected_shear->reconstruction_error > 1.0e-3);
            }

            Mat3x3d const low_rank = {
                {1.0, 2.0, 3.0},
                {2.0, 4.0, 6.0},
                {0.0, 0.0, 0.0},
            };
            CHECK(rank(low_rank) == 1);

            Vec3d const                  normal     = normalized(Vec3d{1.0, -2.0, 0.5});
            std::optional<Mat3x3d> const reflection = householder(normal);
            CHECK(reflection.has_value());
            if (reflection.has_value()) {
                CHECK(orthogonalityError(*reflection) < 1.0e-12);
                CHECK(isNearlyEqual(determinant(*reflection), -1.0, 1.0e-12));
            }
        }

        TEST_CASE("hard scale-aware linalg avoids internal overflow for large finite inputs") {
            Mat3x3d const large_scaled = {
                { 3.0e200,  1.0e200, -2.0e200},
                { 0.5e200, -4.0e200,  2.0e200},
                {-1.0e200, 0.25e200,  5.0e200},
            };
            Svd3x3<core::f64> const decomposition = svd(large_scaled);

            CHECK(isFinite(decomposition.u));
            CHECK(isFinite(decomposition.singular_values));
            CHECK(isFinite(decomposition.v_t));
            CHECK(orthogonalityError(decomposition.u) < 1.0e-10);
            CHECK(orthogonalityError(transpose(decomposition.v_t)) < 1.0e-10);
        }

    } // namespace
} // namespace delta::grfx::math
