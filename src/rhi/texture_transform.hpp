#ifndef DELTA_GRFX_RHI_TEXTURE_TRANSFORM_HPP
#define DELTA_GRFX_RHI_TEXTURE_TRANSFORM_HPP

#include "core/types.hpp"
#include "rhi/texture.hpp"

#include <utility>
#include <vector>

namespace delta::grfx::rhi {

    struct TextureUploadPixels {
        void const           *source = nullptr;
        core::i32             width  = 0;
        core::i32             height = 0;
        std::vector<core::u8> storage;

        [[nodiscard]] void const *data() const noexcept {
            if (!storage.empty()) {
                return storage.data();
            }
            return source;
        }
    };

    [[nodiscard]] constexpr bool swapsTextureAxes(TextureD4Transform transform) noexcept {
        return textureD4TransformSwapsAxes(transform);
    }

    [[nodiscard]] inline TextureUploadPixels transformedTextureUploadPixels(
        void const        *pixels,
        core::i32          width,
        core::i32          height,
        TextureD4Transform transform
    ) {
        core::i32 const transformed_width  = swapsTextureAxes(transform) ? height : width;
        core::i32 const transformed_height = swapsTextureAxes(transform) ? width : height;
        if (transform == TextureD4Transform::Identity) {
            return {.source = pixels, .width = transformed_width, .height = transformed_height, .storage = {}};
        }

        core::usize constexpr kChannels  = 4;
        core::usize const texture_width  = static_cast<core::usize>(width);
        core::usize const texture_height = static_cast<core::usize>(height);
        core::usize const upload_width   = static_cast<core::usize>(transformed_width);
        core::usize const upload_height  = static_cast<core::usize>(transformed_height);
        auto const       *source_pixels  = static_cast<core::u8 const *>(pixels);

        std::vector<core::u8> storage(upload_width * upload_height * kChannels);
        for (core::usize y = 0; y < upload_height; ++y) {
            for (core::usize x = 0; x < upload_width; ++x) {
                core::usize source_x = x;
                core::usize source_y = y;
                switch (transform) {
                    case TextureD4Transform::Identity:
                        break;
                    case TextureD4Transform::RotateCw090:
                        source_x = y;
                        source_y = texture_height - 1U - x;
                        break;
                    case TextureD4Transform::RotateCw180:
                        source_x = texture_width - 1U - x;
                        source_y = texture_height - 1U - y;
                        break;
                    case TextureD4Transform::RotateCw270:
                        source_x = texture_width - 1U - y;
                        source_y = x;
                        break;
                    case TextureD4Transform::MirrorAxisX:
                        source_y = texture_height - 1U - y;
                        break;
                    case TextureD4Transform::MirrorAxisY:
                        source_x = texture_width - 1U - x;
                        break;
                    case TextureD4Transform::MirrorMainD:
                        source_x = y;
                        source_y = x;
                        break;
                    case TextureD4Transform::MirrorAntiD:
                        source_x = texture_width - 1U - y;
                        source_y = texture_height - 1U - x;
                        break;
                }

                core::usize const source = (source_y * texture_width + source_x) * kChannels;
                core::usize const target = (y * upload_width + x) * kChannels;
                for (core::usize channel = 0; channel < kChannels; ++channel) {
                    storage[target + channel] = source_pixels[source + channel];
                }
            }
        }

        return {.source = nullptr, .width = transformed_width, .height = transformed_height, .storage = std::move(storage)};
    }

} // namespace delta::grfx::rhi

#endif // DELTA_GRFX_RHI_TEXTURE_TRANSFORM_HPP
