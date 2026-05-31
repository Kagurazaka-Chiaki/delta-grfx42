#ifndef DELTA_GRFX_RHI_FORMAT_HPP
#define DELTA_GRFX_RHI_FORMAT_HPP

namespace delta::grfx::rhi {

    enum class TextureFormat {
        Unknown,
        R8G8B8A8Srgb,
        R8G8B8A8Unorm,
        R16G16B16A16Float,
        D24Unorm,
        D24UnormS8,
    };

    [[nodiscard]] constexpr char const *textureFormatName(TextureFormat format) noexcept {
        switch (format) {
            case TextureFormat::Unknown:
                return "Unknown";
            case TextureFormat::R8G8B8A8Srgb:
                return "R8G8B8A8Srgb";
            case TextureFormat::R8G8B8A8Unorm:
                return "R8G8B8A8Unorm";
            case TextureFormat::R16G16B16A16Float:
                return "R16G16B16A16Float";
            case TextureFormat::D24Unorm:
                return "D24Unorm";
            case TextureFormat::D24UnormS8:
                return "D24UnormS8";
        }
        return "Unknown";
    }

    [[nodiscard]] constexpr bool isColorTextureFormat(TextureFormat format) noexcept {
        return format == TextureFormat::R8G8B8A8Srgb || format == TextureFormat::R8G8B8A8Unorm ||
               format == TextureFormat::R16G16B16A16Float;
    }

    [[nodiscard]] constexpr bool isDepthTextureFormat(TextureFormat format) noexcept {
        return format == TextureFormat::D24Unorm;
    }

    [[nodiscard]] constexpr bool isDepthStencilTextureFormat(TextureFormat format) noexcept {
        return format == TextureFormat::D24UnormS8;
    }

} // namespace delta::grfx::rhi

#endif // DELTA_GRFX_RHI_FORMAT_HPP
