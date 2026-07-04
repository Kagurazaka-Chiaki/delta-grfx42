#include "rhi/render_target.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::rhi {
    namespace {

        TEST_CASE("RenderTarget descriptor defaults to LDR sRGB color") {
            RenderTargetDesc const desc{
                .extent = {.width = 320, .height = 180}
            };

            CHECK(desc.extent.width == 320);
            CHECK(desc.extent.height == 180);
            CHECK(desc.color_format == TextureFormat::R8G8B8A8Srgb);
        }

        TEST_CASE("RenderTarget descriptor can request HDR scene color") {
            RenderTargetDesc const desc{
                .extent       = {.width = 640, .height = 360},
                .color_format = TextureFormat::R16G16B16A16Float,
            };

            CHECK(desc.color_format == TextureFormat::R16G16B16A16Float);
        }

    } // namespace
} // namespace delta::grfx::rhi
