#include "asset/texture/texture_asset.hpp"
#include "math/vector/vec_ops.hpp"
#include "render/ibl/cubemap_pixels.hpp"

#include <doctest/doctest.h>

#include <vector>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] asset::texture::TextureAsset makeSolidTexture(core::u8 red, core::u8 green, core::u8 blue) {
            asset::texture::TextureAsset texture;
            texture.width  = 2;
            texture.height = 2;
            texture.pixels = {
                red,
                green,
                blue,
                255,
                red,
                green,
                blue,
                255,
                red,
                green,
                blue,
                255,
                red,
                green,
                blue,
                255,
            };
            return texture;
        }

        TEST_CASE("R16G16B16A16F writer clamps negative RGB and writes opaque alpha") {
            CpuCubemapImage image = makeConstantCpuCubemap(1, math::Vec3{-1.0F, 0.5F, 1.0F});

            std::vector<core::u16> pixels;
            writeR16G16B16A16Float(pixels, image, 0);

            CHECK(pixels.size() == 4U);
            if (pixels.size() != 4U) {
                return;
            }
            CHECK(pixels[0] == 0x0000U);
            CHECK(pixels[1] == 0x3800U);
            CHECK(pixels[2] == 0x3C00U);
            CHECK(pixels[3] == 0x3C00U);
        }

        TEST_CASE("irradiance source cubemap builds valid linear image") {
            LoadedSkyboxFaces loaded_faces;
            loaded_faces.extent = {.width = 2, .height = 2};
            for (asset::texture::TextureAsset &face: loaded_faces.faces) {
                face = makeSolidTexture(255, 0, 0);
            }

            CpuCubemapImage const image = makeIrradianceSourceCubemap(loaded_faces, 2);

            CHECK(image.isValid());
            CHECK(image.size == 2U);
            if (!image.isValid()) {
                return;
            }
            CHECK(math::isNearlyEqual(image.texel(CubemapFace::PositiveX, 0, 0), math::Vec3{1.0F, 0.0F, 0.0F}));
        }

    } // namespace
} // namespace delta::grfx::render
