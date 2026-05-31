#include <doctest/doctest.h>

#include "image/pixel_format.hpp"

namespace delta::grfx::image {
    namespace {

        TEST_CASE("pixel format names are stable") {
            CHECK(pixelFormatName(PixelFormat::Unknown) == doctest::String("Unknown"));
            CHECK(pixelFormatName(PixelFormat::R8G8B8A8Srgb) == doctest::String("R8G8B8A8Srgb"));
            CHECK(pixelFormatName(PixelFormat::R8G8B8A8Unorm) == doctest::String("R8G8B8A8Unorm"));
        }

    } // namespace
} // namespace delta::grfx::image
