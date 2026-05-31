#include "math/scalar/scalar.hpp"
#include "math/vector/vec_ops.hpp"
#include "render/ibl/cubemap_math.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::render {
    namespace {

        TEST_CASE("cubemap texel directions point at face axes") {
            CHECK(math::isNearlyEqual(cubemapTexelDirection(CubemapFace::PositiveX, 1, 1, 3), math::Vec3{1.0F, 0.0F, 0.0F}));
            CHECK(math::isNearlyEqual(cubemapTexelDirection(CubemapFace::NegativeX, 1, 1, 3), math::Vec3{-1.0F, 0.0F, 0.0F}));
            CHECK(math::isNearlyEqual(cubemapTexelDirection(CubemapFace::PositiveY, 1, 1, 3), math::Vec3{0.0F, 1.0F, 0.0F}));
            CHECK(math::isNearlyEqual(cubemapTexelDirection(CubemapFace::NegativeY, 1, 1, 3), math::Vec3{0.0F, -1.0F, 0.0F}));
            CHECK(math::isNearlyEqual(cubemapTexelDirection(CubemapFace::PositiveZ, 1, 1, 3), math::Vec3{0.0F, 0.0F, 1.0F}));
            CHECK(math::isNearlyEqual(cubemapTexelDirection(CubemapFace::NegativeZ, 1, 1, 3), math::Vec3{0.0F, 0.0F, -1.0F}));
        }

        TEST_CASE("cubemap texel solid angles sum to sphere area") {
            constexpr core::u32 kSize = 32;

            math::Scalar sum = 0.0F;
            for (core::u32 face = 0; face < kCubemapFaceCount; ++face) {
                for (core::u32 y = 0; y < kSize; ++y) {
                    for (core::u32 x = 0; x < kSize; ++x) {
                        sum += cubemapTexelSolidAngle(x, y, kSize);
                    }
                }
            }

            CHECK(math::isNearlyEqual(sum, 4.0F * math::kPi, 1.0e-4F));
        }

        TEST_CASE("cubemap face orientation preserves expected edge signs") {
            math::Vec3 const positive_z_top_left = cubemapTexelDirection(CubemapFace::PositiveZ, 0, 0, 2);
            CHECK(positive_z_top_left.x < 0.0F);
            CHECK(positive_z_top_left.y > 0.0F);
            CHECK(positive_z_top_left.z > 0.0F);

            math::Vec3 const positive_x_top_left = cubemapTexelDirection(CubemapFace::PositiveX, 0, 0, 2);
            CHECK(positive_x_top_left.x > 0.0F);
            CHECK(positive_x_top_left.y > 0.0F);
            CHECK(positive_x_top_left.z > 0.0F);
        }

    } // namespace
} // namespace delta::grfx::render
