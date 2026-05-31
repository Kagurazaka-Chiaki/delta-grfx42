#include "math/vector.hpp"

#include <doctest/doctest.h>

#include "color/color.hpp"

namespace delta::grfx::color {
    namespace {

        TEST_CASE("rgba helpers default alpha to opaque") {
            CHECK(linearRgba(0.25F, 0.5F, 0.75F) == LinearRgba{0.25F, 0.5F, 0.75F, 1.0F});
            CHECK(linearRgba(0.25F, 0.5F, 0.75F, 0.5F) == LinearRgba{0.25F, 0.5F, 0.75F, 0.5F});
            CHECK(srgbRgba(0.25F, 0.5F, 0.75F) == SrgbRgba{0.25F, 0.5F, 0.75F, 1.0F});
            CHECK(srgbRgba(0.25F, 0.5F, 0.75F, 0.5F) == SrgbRgba{0.25F, 0.5F, 0.75F, 0.5F});
        }

        TEST_CASE("common linear color constants expose expected values") {
            CHECK(kLinearBlack == LinearRgba{0.0F, 0.0F, 0.0F, 1.0F});
            CHECK(kLinearWhite == LinearRgba{1.0F, 1.0F, 1.0F, 1.0F});
            CHECK(kLinearRed == LinearRgba{1.0F, 0.0F, 0.0F, 1.0F});
            CHECK(kLinearGreen == LinearRgba{0.0F, 1.0F, 0.0F, 1.0F});
            CHECK(kLinearBlue == LinearRgba{0.0F, 0.0F, 1.0F, 1.0F});
            CHECK(kLinearTransparent == LinearRgba{0.0F, 0.0F, 0.0F, 0.0F});
        }

        TEST_CASE("rgba colors convert to vec4 in channel order") {
            CHECK(toVec4(LinearRgba{0.25F, 0.5F, 0.75F, 0.125F}) == math::Vec4{0.25F, 0.5F, 0.75F, 0.125F});
            CHECK(toVec4(SrgbRgba{0.25F, 0.5F, 0.75F, 0.125F}) == math::Vec4{0.25F, 0.5F, 0.75F, 0.125F});
        }

        TEST_CASE("linear and sRGB transfer functions round trip normalized channels") {
            LinearRgba const linear{0.0F, 0.18F, 0.5F, 1.0F};
            SrgbRgba const   srgb       = linearToSrgbSaturate(linear);
            LinearRgba const round_trip = srgbToLinearSaturate(srgb);

            CHECK(round_trip.r == doctest::Approx(linear.r));
            CHECK(round_trip.g == doctest::Approx(linear.g).epsilon(0.0001));
            CHECK(round_trip.b == doctest::Approx(linear.b).epsilon(0.0001));
            CHECK(round_trip.a == doctest::Approx(linear.a));
        }

        TEST_CASE("sRGB channel functions expose saturating and unclamped variants") {
            CHECK(srgb::encodeChannel<0, 1>(0.18F) == doctest::Approx(0.4613561F).epsilon(0.0001));
            CHECK(srgb::decodeChannel<0, 1>(0.4613561F) == doctest::Approx(0.18F).epsilon(0.0001));
            CHECK(srgb::encodeChannelSaturate(-1.0F) == doctest::Approx(0.0F));
            CHECK(srgb::encodeChannelSaturate(2.0F) == doctest::Approx(1.0F));
        }

        TEST_CASE("Srgba8 packs normalized encoded color and linear color") {
            CHECK(normalizedToU8(0.0F) == 0);
            CHECK(normalizedToU8(1.0F) == 255);
            CHECK(normalizedToU8(-1.0F) == 0);
            CHECK(normalizedToU8(2.0F) == 255);

            CHECK(packSrgba8(SrgbRgba{0.0F, 0.5F, 1.0F, 1.0F}) == Srgba8{0, 128, 255, 255});
            CHECK(linearToSrgba8(LinearRgba{0.18F, 0.18F, 0.18F, 1.0F}) == Srgba8{118, 118, 118, 255});
        }

        TEST_CASE("Srgba8 unpacks to linear color through sRGB transfer") {
            CHECK(srgba8ToLinear(Srgba8{0, 0, 0, 255}).r == doctest::Approx(0.0F));
            CHECK(srgba8ToLinear(Srgba8{255, 255, 255, 255}).r == doctest::Approx(1.0F));
            CHECK(srgba8ToLinear(Srgba8{128, 128, 128, 255}).r == doctest::Approx(0.21586F).epsilon(0.001F));
        }

        TEST_CASE("encoding constants separate runtime metadata from value types") {
            CHECK(kSceneLinearEncoding.transfer == TransferFunction::Linear);
            CHECK(kSceneLinearEncoding.primaries == ColorPrimaries::SrgbRec709);
            CHECK(kSrgbEncoding.transfer == TransferFunction::Srgb);
            CHECK(kSrgbEncoding.alpha == AlphaAssociation::Straight);
        }

    } // namespace
} // namespace delta::grfx::color
