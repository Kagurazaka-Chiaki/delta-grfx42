#include "core/types.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector/vec_ops.hpp"
#include "render/ibl/specular_prefilter_bake.hpp"

#include <doctest/doctest.h>

#include <vector>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] bool allTexelsNear(CpuSpecularPrefilteredCubemap const &image, math::Vec3 expected, math::Scalar epsilon) {
            if (!image.isValid()) {
                return false;
            }

            for (CpuSpecularPrefilterMip const &mip: image.mips) {
                for (core::u32 face = 0; face < kCubemapFaceCount; ++face) {
                    CubemapFace const cubemap_face = cubemapFaceFromIndex(face);
                    for (core::u32 y = 0; y < mip.size; ++y) {
                        for (core::u32 x = 0; x < mip.size; ++x) {
                            if (!math::isNearlyEqual(mip.texel(cubemap_face, x, y), expected, epsilon)) {
                                return false;
                            }
                        }
                    }
                }
            }
            return true;
        }

        [[nodiscard]] CpuCubemapImage makePositiveXSource() {
            CpuCubemapImage source = makeConstantCpuCubemap(16, math::Vec3{0.0F, 0.0F, 0.0F});
            source.faces[cubemapFaceIndex(CubemapFace::PositiveX)].assign(
                static_cast<core::usize>(source.size) * source.size,
                math::Vec3{1.0F, 0.0F, 0.0F}
            );
            return source;
        }

        TEST_CASE("specular prefilter returns invalid image for invalid input") {
            CpuSpecularPrefilteredCubemap const result = bakeSpecularPrefilteredCubemap(SpecularPrefilterBakeDesc{});
            CHECK_FALSE(result.isValid());
        }

        TEST_CASE("specular prefilter preserves black source") {
            CpuCubemapImage const source = makeConstantCpuCubemap(8, math::Vec3{0.0F, 0.0F, 0.0F});

            CpuSpecularPrefilteredCubemap const result = bakeSpecularPrefilteredCubemap({
                .source       = &source,
                .base_size    = 4,
                .mip_count    = 3,
                .sample_count = 16,
            });

            CHECK(result.isValid());
            CHECK(allTexelsNear(result, math::Vec3{0.0F, 0.0F, 0.0F}, 1.0e-6F));
        }

        TEST_CASE("specular prefilter preserves white furnace") {
            CpuCubemapImage const source = makeConstantCpuCubemap(8, math::Vec3{1.0F, 1.0F, 1.0F});

            CpuSpecularPrefilteredCubemap const result = bakeSpecularPrefilteredCubemap({
                .source       = &source,
                .base_size    = 4,
                .mip_count    = 3,
                .sample_count = 16,
            });

            CHECK(result.isValid());
            CHECK(allTexelsNear(result, math::Vec3{1.0F, 1.0F, 1.0F}, 1.0e-5F));
        }

        TEST_CASE("specular prefilter builds valid mip chain and packing") {
            CpuCubemapImage const source = makeConstantCpuCubemap(8, math::Vec3{0.25F, 0.5F, 0.75F});

            CpuSpecularPrefilteredCubemap const result = bakeSpecularPrefilteredCubemap({
                .source       = &source,
                .base_size    = 8,
                .mip_count    = 4,
                .sample_count = 8,
            });

            CHECK(result.isValid());
            CHECK(result.mipCount() == 4U);
            if (!result.isValid() || result.mipCount() != 4U) {
                return;
            }

            CHECK(result.mips[0].size == 8U);
            CHECK(result.mips[1].size == 4U);
            CHECK(result.mips[2].size == 2U);
            CHECK(result.mips[3].size == 1U);

            std::vector<core::u16> pixels;
            writeR16G16B16A16Float(pixels, result, 1U, cubemapFaceIndex(CubemapFace::PositiveX));
            CHECK(pixels.size() == static_cast<core::usize>(result.mips[1].size) * result.mips[1].size * 4U);
            if (pixels.size() >= 4U) {
                CHECK(pixels[3] == 0x3C00U);
            }
        }

        TEST_CASE("specular prefilter rough mips mix directional source more than sharp mip") {
            CpuCubemapImage const source = makePositiveXSource();

            CpuSpecularPrefilteredCubemap const result = bakeSpecularPrefilteredCubemap({
                .source       = &source,
                .base_size    = 8,
                .mip_count    = 3,
                .sample_count = 64,
            });

            CHECK(result.isValid());
            CHECK(result.mipCount() == 3U);
            if (!result.isValid() || result.mipCount() != 3U) {
                return;
            }

            math::Vec3 const sharp_positive_x = result.mips[0].texel(CubemapFace::PositiveX, 4, 4);
            math::Vec3 const sharp_positive_y = result.mips[0].texel(CubemapFace::PositiveY, 4, 4);
            math::Vec3 const rough_positive_x = result.mips[2].texel(CubemapFace::PositiveX, 0, 0);
            math::Vec3 const rough_positive_y = result.mips[2].texel(CubemapFace::PositiveY, 0, 0);

            CHECK(sharp_positive_x.x > 0.9F);
            CHECK(sharp_positive_y.x < 0.1F);
            CHECK(rough_positive_x.x < sharp_positive_x.x);
            CHECK(rough_positive_y.x > sharp_positive_y.x);
        }

    } // namespace
} // namespace delta::grfx::render
