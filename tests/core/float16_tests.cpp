#include "core/float16.hpp"

#include <doctest/doctest.h>

#include <limits>

namespace delta::grfx::core {
    namespace {

        TEST_CASE("floatToHalfBits packs common values") {
            CHECK(floatToHalfBits(0.0F) == 0x0000U);
            CHECK(floatToHalfBits(1.0F) == 0x3C00U);
            CHECK(floatToHalfBits(0.5F) == 0x3800U);
        }

        TEST_CASE("floatToHalfBits preserves negative zero sign and underflows tiny values") {
            CHECK(floatToHalfBits(-0.0F) == 0x8000U);
            CHECK(floatToHalfBits(1.0e-8F) == 0x0000U);
        }

        TEST_CASE("floatToHalfBits maps infinity and NaN to half exponent all ones") {
            CHECK(floatToHalfBits(std::numeric_limits<float>::infinity()) == 0x7C00U);
            CHECK((floatToHalfBits(std::numeric_limits<float>::quiet_NaN()) & 0x7C00U) == 0x7C00U);
        }

    } // namespace
} // namespace delta::grfx::core
