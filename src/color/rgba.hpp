#ifndef DELTA_GRFX_COLOR_RGBA_HPP
#define DELTA_GRFX_COLOR_RGBA_HPP

#include "math/scalar.hpp"
#include "math/vector.hpp"

namespace delta::grfx::color {

    /*
     * LinearRgba 表达场景线性浮点 RGBA 颜色值，RGB 与线性光强成正比。
     * 它适合 shader 光照、材质计算和 HDR 中间结果。
     */
    struct LinearRgba {
        math::Scalar r = 0.0F;
        math::Scalar g = 0.0F;
        math::Scalar b = 0.0F;
        math::Scalar a = 1.0F;

        [[nodiscard]] constexpr bool operator==(LinearRgba const &) const noexcept = default;
    };

    /*
     * SrgbRgba 表达已按 sRGB transfer curve 编码的归一化浮点 RGB 值。
     * 它用于 LDR 图片、PNG 或显示输出的中间表达；不要直接用于光照计算。
     */
    struct SrgbRgba {
        math::Scalar r = 0.0F;
        math::Scalar g = 0.0F;
        math::Scalar b = 0.0F;
        math::Scalar a = 1.0F;

        [[nodiscard]] constexpr bool operator==(SrgbRgba const &) const noexcept = default;
    };

    [[nodiscard]] constexpr LinearRgba linearRgba(
        math::Scalar r,
        math::Scalar g,
        math::Scalar b,
        math::Scalar a = 1.0F
    ) noexcept {
        return LinearRgba{.r = r, .g = g, .b = b, .a = a};
    }

    [[nodiscard]] constexpr SrgbRgba srgbRgba(
        math::Scalar r,
        math::Scalar g,
        math::Scalar b,
        math::Scalar a = 1.0F
    ) noexcept {
        return SrgbRgba{.r = r, .g = g, .b = b, .a = a};
    }

    [[nodiscard]] constexpr math::Vec4 toVec4(LinearRgba color) noexcept {
        return math::Vec4{color.r, color.g, color.b, color.a};
    }

    [[nodiscard]] constexpr math::Vec4 toVec4(SrgbRgba color) noexcept {
        return math::Vec4{color.r, color.g, color.b, color.a};
    }

} // namespace delta::grfx::color

#endif // DELTA_GRFX_COLOR_RGBA_HPP
