#ifndef DELTA_GRFX_COLOR_ENCODING_HPP
#define DELTA_GRFX_COLOR_ENCODING_HPP

namespace delta::grfx::color {

    enum class TransferFunction {
        Linear,
        Srgb,
    };

    enum class ColorPrimaries {
        Unspecified,
        SrgbRec709,
        DisplayP3,
        Rec2020,
    };

    enum class AlphaAssociation {
        Straight,
        Premultiplied,
    };

    /*
     * ColorEncoding 描述运行时图片、texture 或 framebuffer readback 的颜色元数据。
     * 编译期颜色值优先使用 LinearRgba / SrgbRgba 这类强类型。
     */
    struct ColorEncoding {
        ColorPrimaries   primaries = ColorPrimaries::Unspecified;
        TransferFunction transfer  = TransferFunction::Linear;
        AlphaAssociation alpha     = AlphaAssociation::Straight;

        [[nodiscard]] constexpr bool operator==(ColorEncoding const &) const noexcept = default;
    };

    inline constexpr ColorEncoding kSceneLinearEncoding{
        .primaries = ColorPrimaries::SrgbRec709,
        .transfer  = TransferFunction::Linear,
        .alpha     = AlphaAssociation::Straight,
    };

    inline constexpr ColorEncoding kSrgbEncoding{
        .primaries = ColorPrimaries::SrgbRec709,
        .transfer  = TransferFunction::Srgb,
        .alpha     = AlphaAssociation::Straight,
    };

} // namespace delta::grfx::color

#endif // DELTA_GRFX_COLOR_ENCODING_HPP
