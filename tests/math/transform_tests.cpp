#include "math/linalg.hpp"
#include "math/transform.hpp"

#include <doctest/doctest.h>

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
        [[nodiscard]] T orthogonalityError(Mat<T, 3, 3> value) noexcept {
            return stableFrobeniusNorm(transpose(value) * value - Mat<T, 3, 3>::identity());
        }

        template<class T>
        [[nodiscard]] std::size_t negativeScaleCount(Vec<T, 3> value) noexcept {
            std::size_t result = 0;
            for (std::size_t index = 0; index < 3; ++index) {
                if (value[index] < T{0}) {
                    ++result;
                }
            }
            return result;
        }

        template<class T>
        void checkExactTrsRoundTrip(TrsDecompositionT<T> value, T epsilon) {
            Mat<T, 4, 4> const matrix = composeTrs(value);

            std::optional<TrsDecompositionT<T>> const decomposition = tryDecomposeTrsExact(matrix, epsilon);

            CHECK(decomposition.has_value());
            if (!decomposition.has_value()) {
                return;
            }

            CHECK(isFinite(decomposition->translation));
            CHECK(isFinite(decomposition->rotation));
            CHECK(isFinite(decomposition->scale));
            CHECK(relativeMatrixError(composeTrs(*decomposition), matrix) < T{100} * epsilon);
            CHECK(orthogonalityError(decomposition->rotation.toMat3()) < T{100} * epsilon);
            CHECK(isNearlyEqual(determinant(decomposition->rotation.toMat3()), T{1}, T{100} * epsilon));
        }

        TEST_CASE("affine extraction round-trips Mat4 values") {
            Affine3d const affine{
                .linear = {
                           {2.0, 0.5, 0.0},
                           {-1.0, 3.0, 0.25},
                           {0.0, 2.0, 4.0},
                           },
                .translation = {5.0, -6.0, 7.0},
            };
            Mat4x4d const matrix = affineToMat4(affine);

            std::optional<Affine3d> const extracted = tryAffineFromMat4(matrix);

            CHECK(isAffine(matrix));
            CHECK(extracted.has_value());
            if (!extracted.has_value()) {
                return;
            }
            CHECK(isNearlyEqual(extracted->linear, affine.linear, 1.0e-12));
            CHECK(isNearlyEqual(extracted->translation, affine.translation, 1.0e-12));
            CHECK(isNearlyEqual(affineToMat4(*extracted), matrix, 1.0e-12));
        }

        TEST_CASE("affine extraction rejects non-affine and non-finite matrices") {
            Mat4x4d non_affine = Mat4x4d::identity();
            non_affine(3, 2)   = 0.25;

            Mat4x4d polluted = Mat4x4d::identity();
            polluted(0, 1)   = kQuietNaNV<core::f64>;

            CHECK_FALSE(isAffine(non_affine));
            CHECK_FALSE(tryAffineFromMat4(non_affine).has_value());
            CHECK_FALSE(isAffine(polluted));
            CHECK_FALSE(tryAffineFromMat4(polluted).has_value());
        }

        TEST_CASE("SO3 accepts proper rotation matrices and rejects invalid rotations") {
            SO3d const    rotation        = SO3d::fromAxisAngle(Vec3d{0.0, 1.0, 0.0}, 0.7);
            Mat3x3d const rotation_matrix = rotation.toMat3();
            Mat3x3d       reflection      = Mat3x3d::identity();
            reflection(0, 0)              = -1.0;
            Mat3x3d shear                 = Mat3x3d::identity();
            shear(0, 1)                   = 0.25;
            Mat3x3d polluted              = Mat3x3d::identity();
            polluted(2, 1)                = kInfinityV<core::f64>;

            std::optional<SO3d> const from_rotation = SO3d::tryFromMat3(rotation_matrix);

            CHECK(from_rotation.has_value());
            if (from_rotation.has_value()) {
                CHECK(isNearlyEqual(*from_rotation, rotation, 1.0e-12));
            }
            CHECK_FALSE(SO3d::tryFromMat3(reflection).has_value());
            CHECK_FALSE(SO3d::tryFromMat3(shear).has_value());
            CHECK_FALSE(SO3d::tryFromMat3(polluted).has_value());
        }

        TEST_CASE("exact TRS decomposition handles identity translation rotation and positive scale") {
            checkExactTrsRoundTrip(
                TrsDecompositiond{
                    .translation = {},
                    .rotation    = SO3d::identity(),
                    .scale       = {1.0, 1.0, 1.0},
            },
                1.0e-12
            );
            checkExactTrsRoundTrip(
                TrsDecompositiond{
                    .translation = {3.0, -4.0, 5.0},
                    .rotation    = SO3d::identity(),
                    .scale       = {1.0,  1.0, 1.0},
            },
                1.0e-12
            );
            checkExactTrsRoundTrip(
                TrsDecompositiond{
                    .translation = {},
                    .rotation    = SO3d::fromAxisAngle(Vec3d{1.0, 2.0, -1.0},
                      0.9),
                    .scale       = {1.0, 1.0, 1.0},
            },
                1.0e-12
            );
            checkExactTrsRoundTrip(
                TrsDecompositiond{
                    .translation = {1.0, 2.0, 3.0},
                    .rotation    = SO3d::fromAxisAngle(Vec3d{0.0, 0.0, 1.0},
                      0.6),
                    .scale       = {2.0, 3.0, 4.0},
            },
                1.0e-12
            );
        }

        TEST_CASE("exact TRS keeps reflection signs in scale") {
            Mat4x4d const single_negative = composeTrs(
                Vec3d{1.0, 2.0, 3.0},
                SO3d::fromAxisAngle(Vec3d{0.0, 1.0, 0.0}, 0.4),
                Vec3d{-2.0, 3.0, 4.0}
            );
            Mat4x4d const three_negative = composeTrs(
                Vec3d{-1.0, 0.5, 2.0},
                SO3d::fromAxisAngle(Vec3d{1.0, 0.0, 0.0}, -0.8),
                Vec3d{-2.0, -3.0, -4.0}
            );

            std::optional<TrsDecompositiond> const single = tryDecomposeTrsExact(single_negative, 1.0e-12);
            std::optional<TrsDecompositiond> const three  = tryDecomposeTrsExact(three_negative, 1.0e-12);

            CHECK(single.has_value());
            CHECK(three.has_value());
            if (!single.has_value() || !three.has_value()) {
                return;
            }

            CHECK(negativeScaleCount(single->scale) == 1);
            CHECK(negativeScaleCount(three->scale) == 1);
            CHECK(isNearlyEqual(determinant(single->rotation.toMat3()), 1.0, 1.0e-10));
            CHECK(isNearlyEqual(determinant(three->rotation.toMat3()), 1.0, 1.0e-10));
            CHECK(relativeMatrixError(composeTrs(*single), single_negative) < 1.0e-10);
            CHECK(relativeMatrixError(composeTrs(*three), three_negative) < 1.0e-10);
        }

        TEST_CASE("exact TRS handles rank-deficient and near-zero scale") {
            Mat4x4d const zero_axis = composeTrs(
                Vec3d{1.0, -2.0, 3.0},
                SO3d::fromAxisAngle(Vec3d{1.0, 1.0, 0.0}, 0.5),
                Vec3d{2.0, 0.0, 4.0}
            );
            Mat4x4d const near_zero_axis = composeTrs(
                Vec3d{},
                SO3d::fromAxisAngle(Vec3d{0.0, 0.0, 1.0}, 0.2),
                Vec3d{1.0e-12, 2.0, 3.0}
            );

            std::optional<TrsDecompositiond> const zero_axis_decomposition = tryDecomposeTrsExact(zero_axis, 1.0e-12);
            std::optional<TrsDecompositiond> const near_zero_decomposition = tryDecomposeTrsExact(near_zero_axis, 1.0e-10);

            CHECK(zero_axis_decomposition.has_value());
            CHECK(near_zero_decomposition.has_value());
            if (zero_axis_decomposition.has_value()) {
                CHECK(relativeMatrixError(composeTrs(*zero_axis_decomposition), zero_axis) < 1.0e-10);
                CHECK(orthogonalityError(zero_axis_decomposition->rotation.toMat3()) < 1.0e-10);
            }
            if (near_zero_decomposition.has_value()) {
                CHECK(isFinite(near_zero_decomposition->rotation));
                CHECK(isFinite(near_zero_decomposition->scale));
                CHECK(relativeMatrixError(composeTrs(*near_zero_decomposition), near_zero_axis) < 1.0e-10);
            }
        }

        TEST_CASE("exact TRS rejects shear while polar projection reports it") {
            Affine3d const shear_affine{
                .linear = {
                           {1.0, 0.35, 0.0},
                           {0.0, 1.0, 0.2},
                           {0.0, 0.0, 1.0},
                           },
                .translation = {2.0, 3.0, 4.0},
            };

            std::optional<TrsDecompositiond> const exact     = tryDecomposeTrsExact(shear_affine, 1.0e-12);
            std::optional<TrsProjectiond> const    projected = projectAffineToTrsPolar(shear_affine, 1.0e-12);

            CHECK_FALSE(exact.has_value());
            CHECK(projected.has_value());
            if (!projected.has_value()) {
                return;
            }
            CHECK(projected->shear_error > 1.0e-3);
            CHECK(projected->reconstruction_error > 1.0e-3);
            CHECK(isNearlyEqual(determinant(projected->trs.rotation.toMat3()), 1.0, 1.0e-10));
            CHECK(relativeMatrixError(projected->trs.rotation.toMat3() * diagonal(projected->trs.scale), shear_affine.linear) > 1.0e-3);
        }

        TEST_CASE("polar TRS projection preserves reflection as one negative scale axis") {
            Affine3d const reflection{
                .linear = {
                           {-2.0, 0.0, 0.0},
                           {0.0, 3.0, 0.0},
                           {0.0, 0.0, 4.0},
                           },
                .translation = {1.0, 2.0, 3.0},
            };

            std::optional<TrsProjectiond> const projected = projectAffineToTrsPolar(reflection, 1.0e-12);

            CHECK(projected.has_value());
            if (!projected.has_value()) {
                return;
            }

            CHECK(projected->had_reflection);
            CHECK(negativeScaleCount(projected->trs.scale) == 1);
            CHECK(isNearlyEqual(determinant(projected->trs.rotation.toMat3()), 1.0, 1.0e-10));
            CHECK(projected->shear_error < 1.0e-12);
            CHECK(projected->reconstruction_error < 1.0e-12);
        }

        TEST_CASE("TRS decomposition handles large and tiny finite scales without non-finite output") {
            Mat4x4d const large = composeTrs(
                Vec3d{1.0e100, -2.0e100, 3.0e100},
                SO3d::fromAxisAngle(Vec3d{1.0, -2.0, 0.5}, 0.4),
                Vec3d{2.0e100, 3.0e100, 4.0e100}
            );
            Mat4x4d const tiny = composeTrs(
                Vec3d{1.0e-100, -2.0e-100, 3.0e-100},
                SO3d::fromAxisAngle(Vec3d{0.0, 1.0, 0.0}, -0.3),
                Vec3d{2.0e-100, 3.0e-100, 4.0e-100}
            );

            std::optional<TrsDecompositiond> const large_decomposition = tryDecomposeTrsExact(large, 1.0e-12);
            std::optional<TrsDecompositiond> const tiny_decomposition  = tryDecomposeTrsExact(tiny, 1.0e-220);

            CHECK(large_decomposition.has_value());
            CHECK(tiny_decomposition.has_value());
            if (large_decomposition.has_value()) {
                CHECK(isFinite(large_decomposition->translation));
                CHECK(isFinite(large_decomposition->rotation));
                CHECK(isFinite(large_decomposition->scale));
                CHECK(relativeMatrixError(composeTrs(*large_decomposition), large) < 1.0e-10);
            }
            if (tiny_decomposition.has_value()) {
                CHECK(isFinite(tiny_decomposition->translation));
                CHECK(isFinite(tiny_decomposition->rotation));
                CHECK(isFinite(tiny_decomposition->scale));
                CHECK(relativeMatrixError(composeTrs(*tiny_decomposition), tiny) < 1.0e-10);
            }
        }

    } // namespace
} // namespace delta::grfx::math
