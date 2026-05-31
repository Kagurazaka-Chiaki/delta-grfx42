#include "math/scalar/scalar.hpp"
#include "math/vector/vec_ops.hpp"
#include "render/ibl/diffuse_irradiance_bake.hpp"

#include <doctest/doctest.h>

#include <cstddef>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] bool allTexelsNear(CpuCubemapImage const &image, math::Vec3 expected, math::Scalar epsilon) {
            if (!image.isValid()) {
                return false;
            }

            for (core::u32 face = 0; face < kCubemapFaceCount; ++face) {
                CubemapFace const cubemap_face = cubemapFaceFromIndex(face);
                for (core::u32 y = 0; y < image.size; ++y) {
                    for (core::u32 x = 0; x < image.size; ++x) {
                        if (!math::isNearlyEqual(image.texel(cubemap_face, x, y), expected, epsilon)) {
                            return false;
                        }
                    }
                }
            }
            return true;
        }

        TEST_CASE("diffuse irradiance bake returns empty image for invalid input") {
            CpuCubemapImage const result = bakeDiffuseIrradiance(DiffuseIrradianceBakeDesc{});
            CHECK_FALSE(result.isValid());
        }

        TEST_CASE("diffuse irradiance bake preserves white furnace") {
            CpuCubemapImage const source = makeConstantCpuCubemap(32, math::Vec3{1.0F, 1.0F, 1.0F});
            CpuCubemapImage const result = bakeDiffuseIrradiance(DiffuseIrradianceBakeDesc{
                .source      = &source,
                .output_size = 4,
            });

            CHECK(result.isValid());
            CHECK(allTexelsNear(result, math::Vec3{1.0F, 1.0F, 1.0F}, 2.0e-3F));
        }

        TEST_CASE("diffuse irradiance bake is deterministic") {
            CpuCubemapImage const source = makeConstantCpuCubemap(16, math::Vec3{0.25F, 0.5F, 0.75F});

            CpuCubemapImage const lhs = bakeDiffuseIrradiance(DiffuseIrradianceBakeDesc{
                .source      = &source,
                .output_size = 4,
            });
            CpuCubemapImage const rhs = bakeDiffuseIrradiance(DiffuseIrradianceBakeDesc{
                .source      = &source,
                .output_size = 4,
            });

            CHECK(lhs.isValid());
            CHECK(rhs.isValid());
            if (!lhs.isValid() || !rhs.isValid()) {
                return;
            }

            for (core::u32 face = 0; face < kCubemapFaceCount; ++face) {
                CubemapFace const cubemap_face = cubemapFaceFromIndex(face);
                for (core::u32 y = 0; y < lhs.size; ++y) {
                    for (core::u32 x = 0; x < lhs.size; ++x) {
                        CHECK(math::isNearlyEqual(lhs.texel(cubemap_face, x, y), rhs.texel(cubemap_face, x, y)));
                    }
                }
            }
        }

        TEST_CASE("diffuse irradiance bake respects colored face orientation") {
            CpuCubemapImage source;
            source.size = 8;
            for (core::u32 face = 0; face < kCubemapFaceCount; ++face) {
                math::Vec3 color{};
                if (cubemapFaceFromIndex(face) == CubemapFace::PositiveX) {
                    color = math::Vec3{1.0F, 0.0F, 0.0F};
                }
                source.faces[face].assign(static_cast<std::size_t>(source.size) * static_cast<std::size_t>(source.size), color);
            }

            CpuCubemapImage const result = bakeDiffuseIrradiance(DiffuseIrradianceBakeDesc{
                .source      = &source,
                .output_size = 3,
            });

            CHECK(result.isValid());
            if (!result.isValid()) {
                return;
            }

            math::Vec3 const positive_x = result.texel(CubemapFace::PositiveX, 1, 1);
            math::Vec3 const negative_x = result.texel(CubemapFace::NegativeX, 1, 1);
            CHECK(positive_x.x > 0.55F);
            CHECK(positive_x.x > positive_x.y);
            CHECK(positive_x.x > positive_x.z);
            CHECK(negative_x.x < 0.05F);
        }

    } // namespace
} // namespace delta::grfx::render
