#include "rhi/format.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::rhi {
    namespace {

        TEST_CASE("Texture format names are stable API-like strings") {
            CHECK(textureFormatName(TextureFormat::Unknown) == doctest::String("Unknown"));
            CHECK(textureFormatName(TextureFormat::R8G8B8A8Srgb) == doctest::String("R8G8B8A8Srgb"));
            CHECK(textureFormatName(TextureFormat::R8G8B8A8Unorm) == doctest::String("R8G8B8A8Unorm"));
            CHECK(textureFormatName(TextureFormat::R16G16B16A16Float) == doctest::String("R16G16B16A16Float"));
            CHECK(textureFormatName(TextureFormat::D24Unorm) == doctest::String("D24Unorm"));
            CHECK(textureFormatName(TextureFormat::D24UnormS8) == doctest::String("D24UnormS8"));
        }

        TEST_CASE("Texture format classification separates color depth and depth-stencil") {
            CHECK(isColorTextureFormat(TextureFormat::R8G8B8A8Srgb));
            CHECK(isColorTextureFormat(TextureFormat::R8G8B8A8Unorm));
            CHECK(isColorTextureFormat(TextureFormat::R16G16B16A16Float));
            CHECK_FALSE(isColorTextureFormat(TextureFormat::D24Unorm));
            CHECK_FALSE(isColorTextureFormat(TextureFormat::D24UnormS8));

            CHECK(isDepthTextureFormat(TextureFormat::D24Unorm));
            CHECK_FALSE(isDepthTextureFormat(TextureFormat::D24UnormS8));

            CHECK(isDepthStencilTextureFormat(TextureFormat::D24UnormS8));
            CHECK_FALSE(isDepthStencilTextureFormat(TextureFormat::D24Unorm));
        }

    } // namespace
} // namespace delta::grfx::rhi
