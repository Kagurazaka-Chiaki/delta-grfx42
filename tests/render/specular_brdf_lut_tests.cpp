#include "core/float16.hpp"
#include "math/scalar/scalar.hpp"
#include "render/ibl/specular_brdf_lut_bake.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::render {
    namespace {

        TEST_CASE("specular BRDF LUT default bake produces finite coefficients") {
            CpuSpecularBrdfLutImage const image = bakeSpecularBrdfLut();

            CHECK(image.isValid());
            CHECK(image.size == kDefaultSpecularBrdfLutSize);
            CHECK(image.texels.size() == static_cast<core::usize>(image.size) * image.size);
            if (!image.isValid()) {
                return;
            }

            for (math::Vec2 const texel: image.texels) {
                CHECK(math::isFinite(texel));
                CHECK(texel.x >= 0.0F);
                CHECK(texel.y >= 0.0F);
            }

            math::Vec2 const low_roughness  = image.texel(image.size - 1U, 0U);
            math::Vec2 const high_roughness = image.texel(image.size - 1U, image.size - 1U);
            CHECK_FALSE(math::isNearlyEqual(low_roughness.x, high_roughness.x, 1.0e-4F));
        }

        TEST_CASE("specular BRDF LUT rejects invalid descriptors") {
            CHECK_FALSE(bakeSpecularBrdfLut({.size = 0, .sample_count = 256}).isValid());
            CHECK_FALSE(bakeSpecularBrdfLut({.size = 16, .sample_count = 0}).isValid());
        }

        TEST_CASE("specular BRDF LUT packs to R16G16B16A16Float") {
            CpuSpecularBrdfLutImage const image = bakeSpecularBrdfLut({
                .size         = 8,
                .sample_count = 32,
            });
            CHECK(image.isValid());
            if (!image.isValid()) {
                return;
            }

            std::vector<core::u16> pixels;
            writeR16G16B16A16Float(pixels, image);

            CHECK(pixels.size() == static_cast<core::usize>(image.size) * image.size * 4U);
            if (pixels.size() < 4U) {
                return;
            }
            for (core::usize texel_index = 0; texel_index < image.texels.size(); ++texel_index) {
                core::usize const base = texel_index * 4U;
                CHECK(pixels[base + 2U] == core::floatToHalfBits(0.0F));
                CHECK(pixels[base + 3U] == core::floatToHalfBits(1.0F));
            }
        }

    } // namespace
} // namespace delta::grfx::render
