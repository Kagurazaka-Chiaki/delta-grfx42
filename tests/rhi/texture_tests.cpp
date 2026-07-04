#include "rhi/texture.hpp"

#include <doctest/doctest.h>

#include <array>

namespace delta::grfx::rhi {
    namespace {

        TEST_CASE("Texture2D descriptor reports default and generated mip counts") {
            std::array<core::u8, 16> pixels{};

            Texture2DDesc base{
                .width           = 4,
                .height          = 4,
                .format          = TextureFormat::R8G8B8A8Srgb,
                .pixels          = pixels.data(),
                .additional_mips = {},
                .generate_mips   = false,
            };
            CHECK(isValidTexture2DDesc(base));
            CHECK(texture2DDescMipCount(base) == 1U);

            base.generate_mips = true;
            CHECK(isValidTexture2DDesc(base));
            CHECK(texture2DDescMipCount(base) == 3U);
        }

        TEST_CASE("Texture2D descriptor validates explicit mip chain") {
            std::array<core::u8, 16>        base_pixels{};
            std::array<core::u8, 4>         mip1_pixels{};
            std::array<core::u8, 4>         mip2_pixels{};
            std::array<Texture2DMipDesc, 2> mips{
                Texture2DMipDesc{.width = 2, .height = 2, .pixels = mip1_pixels.data()},
                Texture2DMipDesc{.width = 1, .height = 1, .pixels = mip2_pixels.data()},
            };

            Texture2DDesc desc{
                .width           = 4,
                .height          = 4,
                .format          = TextureFormat::R8G8B8A8Unorm,
                .pixels          = base_pixels.data(),
                .additional_mips = mips,
                .generate_mips   = false,
            };
            CHECK(isValidTexture2DDesc(desc));
            CHECK(texture2DDescMipCount(desc) == 3U);

            desc.generate_mips = true;
            CHECK_FALSE(isValidTexture2DDesc(desc));

            desc.generate_mips   = false;
            mips[0].width        = 3;
            desc.additional_mips = mips;
            CHECK_FALSE(isValidTexture2DDesc(desc));
        }

        TEST_CASE("Texture2D descriptor rejects generated depth mips") {
            Texture2DDesc desc{
                .width           = 4,
                .height          = 4,
                .format          = TextureFormat::D24Unorm,
                .pixels          = nullptr,
                .additional_mips = {},
                .generate_mips   = true,
            };
            CHECK_FALSE(isValidTexture2DDesc(desc));
        }

        TEST_CASE("TextureCube descriptor validates explicit mip chain") {
            std::array<core::u8, 16> base_pixels{};
            std::array<core::u8, 4>  mip_pixels{};

            TextureCubeDesc desc{};
            desc.format = TextureFormat::R8G8B8A8Srgb;
            for (TextureCubeFaceDesc &face: desc.faces) {
                face = {.width = 2, .height = 2, .pixels = base_pixels.data()};
            }

            TextureCubeMipDesc mip;
            for (TextureCubeFaceDesc &face: mip.faces) {
                face = {.width = 1, .height = 1, .pixels = mip_pixels.data()};
            }
            std::array<TextureCubeMipDesc, 1> mips{mip};
            desc.additional_mips = mips;

            CHECK(isValidTextureCubeDesc(desc));
            CHECK(textureCubeDescMipCount(desc) == 2U);

            mips[0].faces[3].height = 2;
            desc.additional_mips    = mips;
            CHECK_FALSE(isValidTextureCubeDesc(desc));
        }

        TEST_CASE("TextureCube storage descriptor validates image-store compatible storage") {
            TextureCubeStorageDesc desc{
                .size      = 128,
                .format    = TextureFormat::R16G16B16A16Float,
                .mip_count = 6,
            };

            CHECK(isValidTextureCubeStorageDesc(desc));

            desc.format = TextureFormat::R8G8B8A8Srgb;
            CHECK_FALSE(isValidTextureCubeStorageDesc(desc));

            desc.format    = TextureFormat::R16G16B16A16Float;
            desc.mip_count = fullMipCount(desc.size, desc.size) + 1U;
            CHECK_FALSE(isValidTextureCubeStorageDesc(desc));

            desc.mip_count = 1;
            desc.size      = 0;
            CHECK_FALSE(isValidTextureCubeStorageDesc(desc));
        }

        TEST_CASE("Texture views include mip counts") {
            Texture2DView const texture_2d{
                .texture_id = 1,
                .extent     = {.width = 16, .height = 8},
                .format     = TextureFormat::R8G8B8A8Unorm,
                .mip_count  = 4,
            };
            TextureCubeView const texture_cube{
                .texture_id = 2,
                .extent     = {.width = 16, .height = 16},
                .format     = TextureFormat::R16G16B16A16Float,
                .mip_count  = 5,
            };

            CHECK(texture_2d.isValid());
            CHECK(texture_2d.mip_count == 4U);
            CHECK(texture_cube.isValid());
            CHECK(texture_cube.mip_count == 5U);
        }

    } // namespace
} // namespace delta::grfx::rhi
