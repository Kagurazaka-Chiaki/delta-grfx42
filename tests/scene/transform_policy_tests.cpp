#include "math/transform.hpp"
#include "scene/component/transform/policy.hpp"

#include <doctest/doctest.h>

#include <limits>
#include <optional>

namespace delta::grfx::scene {
    namespace {

        [[nodiscard]] math::Scalar relativeMatrixError(math::Mat4x4 actual, math::Mat4x4 expected) noexcept {
            math::Scalar const denominator =
                math::maximum(math::stableFrobeniusNorm(expected), std::numeric_limits<math::Scalar>::min());
            return math::stableFrobeniusNorm(actual - expected) / denominator;
        }

        [[nodiscard]] math::Mat4x4 makeShearMatrix(math::Scalar shear) noexcept {
            math::Affine3 const affine{
                .linear = {
                           {1.0F, shear, 0.0F},
                           {0.0F, 1.0F, 0.0F},
                           {0.0F, 0.0F, 1.0F},
                           },
                .translation = {2.0F, 3.0F, 4.0F},
            };
            return math::affineToMat4(affine);
        }

        TEST_CASE("scene transform policy accepts exact TRS matrices") {
            TransformComponent const source{
                .translation = {1.0F, -2.0F, 3.0F},
                .rotation    = math::SO3::fromAxisAngle(math::Vec3{0.0F,  1.0F, 0.0F},
                  0.5F),
                .scale       = {2.0F,  3.0F, 4.0F},
            };

            std::optional<TransformDecomposeReport> const result =
                tryDecomposeSceneTransform(source.localToWorldMatrix());

            CHECK(result.has_value());
            if (!result.has_value()) {
                return;
            }

            CHECK_FALSE(result->used_projection);
            CHECK_FALSE(result->had_reflection);
            CHECK(result->shear_error == math::Scalar{0});
            CHECK(result->reconstruction_error == math::Scalar{0});
            CHECK(relativeMatrixError(result->transform.localToWorldMatrix(), source.localToWorldMatrix()) < 1.0e-5F);
        }

        TEST_CASE("scene transform policy rejects shear without projection") {
            std::optional<TransformDecomposeReport> const result = tryDecomposeSceneTransform(makeShearMatrix(0.1F));

            CHECK_FALSE(result.has_value());
        }

        TEST_CASE("scene transform policy gates polar projection by error thresholds") {
            TransformDecomposeOptions options{};
            options.allow_polar_projection   = true;
            options.shear_tolerance          = 1.0F;
            options.reconstruction_tolerance = 1.0F;

            std::optional<TransformDecomposeReport> const loose = tryDecomposeSceneTransform(makeShearMatrix(0.1F), options);

            CHECK(loose.has_value());
            if (!loose.has_value()) {
                return;
            }
            CHECK(loose->used_projection);
            CHECK(loose->shear_error > 0.0F);
            CHECK(loose->reconstruction_error > 0.0F);

            options.shear_tolerance          = loose->shear_error * 0.5F;
            options.reconstruction_tolerance = loose->reconstruction_error * 0.5F;

            std::optional<TransformDecomposeReport> const tight = tryDecomposeSceneTransform(makeShearMatrix(0.1F), options);

            CHECK_FALSE(tight.has_value());
        }

        TEST_CASE("scene transform policy rejects non-affine matrices") {
            math::Mat4x4 non_affine = math::Mat4x4::identity();
            non_affine(3, 0)        = 0.25F;

            std::optional<TransformDecomposeReport> const result = tryDecomposeSceneTransform(non_affine);

            CHECK_FALSE(result.has_value());
        }

    } // namespace
} // namespace delta::grfx::scene
