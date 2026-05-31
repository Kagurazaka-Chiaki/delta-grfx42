#ifndef DELTA_GRFX_COORDINATE_TEXTURE_HPP
#define DELTA_GRFX_COORDINATE_TEXTURE_HPP

#include <optional>
#include <string_view>

namespace delta::grfx::coordinate {

    enum class TextureVOrigin {
        Top,
        Bottom,
    };

    [[nodiscard]] constexpr char const *textureVOriginName(TextureVOrigin origin) noexcept {
        switch (origin) {
            case TextureVOrigin::Top:
                return "top";
            case TextureVOrigin::Bottom:
                return "bottom";
        }

        return "unknown";
    }

    [[nodiscard]] constexpr std::optional<TextureVOrigin> parseTextureVOrigin(std::string_view text) noexcept {
        if (text == "top") {
            return TextureVOrigin::Top;
        }
        if (text == "bottom") {
            return TextureVOrigin::Bottom;
        }
        return std::nullopt;
    }

    [[nodiscard]] constexpr bool shouldFlipDecodedRows(
        TextureVOrigin decoded_origin,
        TextureVOrigin desired_origin
    ) noexcept {
        return decoded_origin != desired_origin;
    }

} // namespace delta::grfx::coordinate

#endif // DELTA_GRFX_COORDINATE_TEXTURE_HPP
