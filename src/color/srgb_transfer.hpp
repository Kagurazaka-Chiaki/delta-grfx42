#ifndef DELTA_GRFX_COLOR_SRGB_TRANSFER_HPP
#define DELTA_GRFX_COLOR_SRGB_TRANSFER_HPP

#include "math/scalar.hpp"

#include <cmath>

#include "color/rgba.hpp"

namespace delta::grfx::color {

    namespace srgb {

        inline constexpr math::Scalar kLinearSegmentLimit  = 0.0031308F;  // 线性输入段的分界点。
        inline constexpr math::Scalar kEncodedSegmentLimit = 0.04045F;    // sRGB 编码段的分界点。
        inline constexpr math::Scalar kLinearScale         = 12.92F;      // 低亮度线性段斜率。
        inline constexpr math::Scalar kTransferA           = 1.055F;      // 幂函数段的缩放系数。
        inline constexpr math::Scalar kTransferB           = 0.055F;      // 幂函数段的偏移量。
        inline constexpr math::Scalar kEncodeExponent      = 1.0F / 2.4F; // linear -> sRGB 指数。
        inline constexpr math::Scalar kDecodeExponent      = 2.4F;        // sRGB -> linear 指数。

        template<int LowerBound, int UpperBound>
        [[nodiscard]] inline math::Scalar encodeChannel(math::Scalar linear) noexcept {
            static_assert(LowerBound == 0 && UpperBound == 1, "sRGB channel transfer only supports [0, 1].");

            if (linear <= kLinearSegmentLimit) {
                return kLinearScale * linear;
            }
            return kTransferA * static_cast<math::Scalar>(std::pow(linear, kEncodeExponent)) - kTransferB;
        }

        template<int LowerBound, int UpperBound>
        [[nodiscard]] inline math::Scalar decodeChannel(math::Scalar encoded) noexcept {
            static_assert(LowerBound == 0 && UpperBound == 1, "sRGB channel transfer only supports [0, 1].");

            if (encoded <= kEncodedSegmentLimit) {
                return encoded / kLinearScale;
            }
            return static_cast<math::Scalar>(std::pow((encoded + kTransferB) / kTransferA, kDecodeExponent));
        }

        [[nodiscard]] inline math::Scalar encodeChannelSaturate(math::Scalar linear) noexcept {
            return encodeChannel<0, 1>(math::saturate(linear));
        }

        [[nodiscard]] inline math::Scalar decodeChannelSaturate(math::Scalar encoded) noexcept {
            return decodeChannel<0, 1>(math::saturate(encoded));
        }

    } // namespace srgb

    [[nodiscard]] inline SrgbRgba linearToSrgbSaturate(LinearRgba color) noexcept {
        return SrgbRgba{
            .r = srgb::encodeChannelSaturate(color.r),
            .g = srgb::encodeChannelSaturate(color.g),
            .b = srgb::encodeChannelSaturate(color.b),
            .a = math::saturate(color.a),
        };
    }

    [[nodiscard]] inline LinearRgba srgbToLinearSaturate(SrgbRgba color) noexcept {
        return LinearRgba{
            .r = srgb::decodeChannelSaturate(color.r),
            .g = srgb::decodeChannelSaturate(color.g),
            .b = srgb::decodeChannelSaturate(color.b),
            .a = math::saturate(color.a),
        };
    }

} // namespace delta::grfx::color

#endif // DELTA_GRFX_COLOR_SRGB_TRANSFER_HPP
