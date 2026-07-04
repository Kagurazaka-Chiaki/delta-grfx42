#include "rhi/types.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::rhi {
    namespace {

        TEST_CASE("Extent2D defaults to invalid empty size") {
            Extent2D const extent;

            CHECK(extent.width == 0);
            CHECK(extent.height == 0);
            CHECK_FALSE(isValidExtent(extent));
        }

        TEST_CASE("Extent2D validity requires positive width and height") {
            CHECK(isValidExtent({.width = 1, .height = 1}));
            CHECK(isValidExtent({.width = 1920, .height = 1080}));

            CHECK_FALSE(isValidExtent({.width = 0, .height = 1}));
            CHECK_FALSE(isValidExtent({.width = 1, .height = 0}));
            CHECK_FALSE(isValidExtent({.width = -1, .height = 1}));
            CHECK_FALSE(isValidExtent({.width = 1, .height = -1}));
        }

    } // namespace
} // namespace delta::grfx::rhi
