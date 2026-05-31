#ifndef DELTA_GRFX_COLOR_PACKED_HPP
#define DELTA_GRFX_COLOR_PACKED_HPP

#include "core/types.hpp"
#include "math/scalar.hpp"

#include "color/rgba.hpp"
#include "color/srgb_transfer.hpp"

namespace delta::grfx::color {

    struct Srgba8 {
        core::u8 r = 0;
        core::u8 g = 0;
        core::u8 b = 0;
        core::u8 a = 255;

        [[nodiscard]] constexpr bool operator==(Srgba8 const &) const noexcept = default;
    };

    [[nodiscard]] constexpr core::u8 normalizedToU8(math::Scalar value) noexcept {
        math::Scalar const clamped = math::saturate(value);
        return static_cast<core::u8>(clamped * 255.0F + 0.5F);
    }

    [[nodiscard]] constexpr math::Scalar u8ToNormalized(core::u8 value) noexcept {
        return static_cast<math::Scalar>(value) / 255.0F;
    }

    [[nodiscard]] inline Srgba8 packSrgba8(SrgbRgba color) noexcept {
        return Srgba8{
            .r = normalizedToU8(color.r),
            .g = normalizedToU8(color.g),
            .b = normalizedToU8(color.b),
            .a = normalizedToU8(color.a),
        };
    }

    [[nodiscard]] inline Srgba8 linearToSrgba8(LinearRgba color) noexcept {
        return packSrgba8(linearToSrgbSaturate(color));
    }

    [[nodiscard]] inline SrgbRgba unpackSrgba8(Srgba8 color) noexcept {
        return SrgbRgba{
            .r = u8ToNormalized(color.r),
            .g = u8ToNormalized(color.g),
            .b = u8ToNormalized(color.b),
            .a = u8ToNormalized(color.a),
        };
    }

    [[nodiscard]] inline LinearRgba srgba8ToLinear(Srgba8 color) noexcept {
        return srgbToLinearSaturate(unpackSrgba8(color));
    }

} // namespace delta::grfx::color

#endif // DELTA_GRFX_COLOR_PACKED_HPP
