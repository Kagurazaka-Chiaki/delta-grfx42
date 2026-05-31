#ifndef DELTA_GRFX_IMAGE_PIXEL_FORMAT_HPP
#define DELTA_GRFX_IMAGE_PIXEL_FORMAT_HPP

namespace delta::grfx::image {

    enum class PixelFormat {
        Unknown,
        R8G8B8A8Srgb,
        R8G8B8A8Unorm,
    };

    [[nodiscard]] constexpr char const *pixelFormatName(PixelFormat format) noexcept {
        switch (format) {
            case PixelFormat::Unknown:
                return "Unknown";
            case PixelFormat::R8G8B8A8Srgb:
                return "R8G8B8A8Srgb";
            case PixelFormat::R8G8B8A8Unorm:
                return "R8G8B8A8Unorm";
        }
        return "Unknown";
    }

} // namespace delta::grfx::image

#endif // DELTA_GRFX_IMAGE_PIXEL_FORMAT_HPP
