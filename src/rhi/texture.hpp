#ifndef DELTA_GRFX_RHI_TEXTURE_HPP
#define DELTA_GRFX_RHI_TEXTURE_HPP

#include "core/result.hpp"
#include "core/types.hpp"
#include "rhi/format.hpp"
#include "rhi/types.hpp"

#include <array>
#include <span>

namespace delta::grfx::rhi {

    enum class TextureD4Transform {
        Identity,
        RotateCw090,
        RotateCw180,
        RotateCw270,
        MirrorAxisX,
        MirrorAxisY,
        MirrorMainD,
        MirrorAntiD,
    };

    [[nodiscard]] constexpr bool textureD4TransformSwapsAxes(TextureD4Transform transform) noexcept {
        switch (transform) {
            case TextureD4Transform::Identity:
            case TextureD4Transform::RotateCw180:
            case TextureD4Transform::MirrorAxisX:
            case TextureD4Transform::MirrorAxisY:
                return false;
            case TextureD4Transform::RotateCw090:
            case TextureD4Transform::RotateCw270:
            case TextureD4Transform::MirrorMainD:
            case TextureD4Transform::MirrorAntiD:
                return true;
        }
        return false;
    }

    [[nodiscard]] constexpr core::u32 fullMipCount(core::i32 width, core::i32 height) noexcept {
        if (width <= 0 || height <= 0) {
            return 0;
        }

        core::u32 size      = static_cast<core::u32>(width > height ? width : height);
        core::u32 mip_count = 1;
        while (size > 1U) {
            size = size / 2U;
            ++mip_count;
        }
        return mip_count;
    }

    [[nodiscard]] constexpr core::i32 mipDimension(core::i32 base_size, core::u32 mip_level) noexcept {
        if (base_size <= 0) {
            return 0;
        }

        core::i32 dimension = base_size;
        for (core::u32 level = 0; level < mip_level; ++level) {
            dimension = dimension > 1 ? dimension / 2 : 1;
        }
        return dimension;
    }

    struct Texture2DView {
        core::u32     texture_id = 0;
        Extent2D      extent;
        TextureFormat format    = TextureFormat::R8G8B8A8Srgb;
        core::u32     mip_count = 1;

        void bindToSlot(core::u32 texture_slot) const;

        [[nodiscard]] bool isValid() const noexcept {
            return texture_id != 0 && extent.width > 0 && extent.height > 0 && mip_count > 0;
        }
    };

    struct TextureCubeView {
        core::u32     texture_id = 0;
        Extent2D      extent;
        TextureFormat format    = TextureFormat::R8G8B8A8Srgb;
        core::u32     mip_count = 1;

        void bindToSlot(core::u32 texture_slot) const;

        [[nodiscard]] bool isValid() const noexcept {
            return texture_id != 0 && extent.width > 0 && extent.height > 0 && extent.width == extent.height &&
                   mip_count > 0;
        }
    };

    struct Texture2DMipDesc {
        core::i32          width     = 0;
        core::i32          height    = 0;
        void const        *pixels    = nullptr;
        TextureD4Transform transform = TextureD4Transform::Identity;
    };

    struct Texture2DDesc {
        core::i32                         width     = 0;
        core::i32                         height    = 0;
        TextureFormat                     format    = TextureFormat::R8G8B8A8Srgb;
        void const                       *pixels    = nullptr;
        TextureD4Transform                transform = TextureD4Transform::Identity;
        std::span<Texture2DMipDesc const> additional_mips;
        bool                              generate_mips = false;
    };

    struct TextureCubeFaceDesc {
        core::i32          width     = 0;
        core::i32          height    = 0;
        void const        *pixels    = nullptr;
        TextureD4Transform transform = TextureD4Transform::Identity;
    };

    struct TextureCubeMipDesc {
        std::array<TextureCubeFaceDesc, 6> faces;
    };

    struct TextureCubeDesc {
        std::array<TextureCubeFaceDesc, 6>  faces;
        TextureFormat                       format = TextureFormat::R8G8B8A8Srgb;
        std::span<TextureCubeMipDesc const> additional_mips;
    };

    struct TextureCubeStorageDesc {
        core::i32     size      = 0;
        TextureFormat format    = TextureFormat::R8G8B8A8Srgb;
        core::u32     mip_count = 1;
    };

    enum class TextureImageAccess {
        ReadOnly,
        WriteOnly,
        ReadWrite,
    };

    [[nodiscard]] constexpr Extent2D transformedTextureExtent(
        core::i32          width,
        core::i32          height,
        TextureD4Transform transform
    ) noexcept {
        return textureD4TransformSwapsAxes(transform) ? Extent2D{.width = height, .height = width}
                                                      : Extent2D{.width = width, .height = height};
    }

    [[nodiscard]] constexpr Extent2D transformedTextureFaceExtent(TextureCubeFaceDesc const &face) noexcept {
        return transformedTextureExtent(face.width, face.height, face.transform);
    }

    [[nodiscard]] constexpr core::u32 texture2DDescMipCount(Texture2DDesc const &desc) noexcept {
        if (!desc.additional_mips.empty()) {
            return static_cast<core::u32>(desc.additional_mips.size()) + 1U;
        }
        if (desc.generate_mips) {
            return fullMipCount(desc.width, desc.height);
        }
        return 1U;
    }

    [[nodiscard]] constexpr core::u32 textureCubeDescMipCount(TextureCubeDesc const &desc) noexcept {
        return static_cast<core::u32>(desc.additional_mips.size()) + 1U;
    }

    [[nodiscard]] constexpr bool isValidTextureCubeStorageDesc(TextureCubeStorageDesc const &desc) noexcept {
        return desc.size > 0 &&
               (desc.format == TextureFormat::R8G8B8A8Unorm || desc.format == TextureFormat::R16G16B16A16Float) &&
               desc.mip_count > 0 &&
               desc.mip_count <= fullMipCount(desc.size, desc.size);
    }

    [[nodiscard]] constexpr bool isValidTexture2DDesc(Texture2DDesc const &desc) noexcept {
        if (desc.width <= 0 || desc.height <= 0 || desc.format == TextureFormat::Unknown) {
            return false;
        }
        if (desc.generate_mips && !desc.additional_mips.empty()) {
            return false;
        }
        if (desc.generate_mips && !isColorTextureFormat(desc.format)) {
            return false;
        }
        if (!desc.additional_mips.empty() && texture2DDescMipCount(desc) > fullMipCount(desc.width, desc.height)) {
            return false;
        }
        if (desc.format == TextureFormat::R16G16B16A16Float && desc.transform != TextureD4Transform::Identity) {
            return false;
        }

        for (core::usize index = 0; index < desc.additional_mips.size(); ++index) {
            Texture2DMipDesc const &mip       = desc.additional_mips[index];
            core::u32 const         mip_level = static_cast<core::u32>(index + 1U);
            if (mip.pixels == nullptr) {
                return false;
            }
            if (mip.width != mipDimension(desc.width, mip_level) ||
                mip.height != mipDimension(desc.height, mip_level)) {
                return false;
            }
            if (desc.format == TextureFormat::R16G16B16A16Float && mip.transform != TextureD4Transform::Identity) {
                return false;
            }
        }
        return true;
    }

    [[nodiscard]] constexpr bool isValidTextureCubeDesc(TextureCubeDesc const &desc) noexcept {
        if (desc.format != TextureFormat::R8G8B8A8Srgb && desc.format != TextureFormat::R8G8B8A8Unorm &&
            desc.format != TextureFormat::R16G16B16A16Float) {
            return false;
        }

        TextureCubeFaceDesc const &first        = desc.faces.front();
        Extent2D const             first_extent = transformedTextureFaceExtent(first);
        if (first.width <= 0 || first.height <= 0 || first.pixels == nullptr ||
            first_extent.width != first_extent.height) {
            return false;
        }
        if (!desc.additional_mips.empty() &&
            textureCubeDescMipCount(desc) > fullMipCount(first_extent.width, first_extent.height)) {
            return false;
        }

        for (TextureCubeFaceDesc const &face: desc.faces) {
            Extent2D const face_extent = transformedTextureFaceExtent(face);
            if (face.width <= 0 || face.height <= 0 || face.pixels == nullptr ||
                face_extent.width != first_extent.width || face_extent.height != first_extent.height) {
                return false;
            }
            if (desc.format == TextureFormat::R16G16B16A16Float && face.transform != TextureD4Transform::Identity) {
                return false;
            }
        }

        for (core::usize mip_index = 0; mip_index < desc.additional_mips.size(); ++mip_index) {
            core::u32 const mip_level     = static_cast<core::u32>(mip_index + 1U);
            core::i32 const expected_size = mipDimension(first_extent.width, mip_level);
            for (TextureCubeFaceDesc const &face: desc.additional_mips[mip_index].faces) {
                Extent2D const face_extent = transformedTextureFaceExtent(face);
                if (face.width <= 0 || face.height <= 0 || face.pixels == nullptr ||
                    face_extent.width != expected_size || face_extent.height != expected_size) {
                    return false;
                }
                if (desc.format == TextureFormat::R16G16B16A16Float && face.transform != TextureD4Transform::Identity) {
                    return false;
                }
            }
        }

        return true;
    }

    class Texture2D {
      public:
        Texture2D()                             = default;
        Texture2D(Texture2D const &)            = delete;
        Texture2D &operator=(Texture2D const &) = delete;
        Texture2D(Texture2D &&)                 = delete;
        Texture2D &operator=(Texture2D &&)      = delete;
        ~Texture2D();

        [[nodiscard]] core::Status  create(Texture2DDesc const &desc);
        void                        destroy();
        [[nodiscard]] bool          copyFrom(Texture2DView source);
        void                        bindToSlot(core::u32 texture_slot) const;
        [[nodiscard]] bool          isValid() const noexcept;
        [[nodiscard]] Extent2D      extent() const noexcept;
        [[nodiscard]] TextureFormat format() const noexcept;
        [[nodiscard]] core::u32     mipCount() const noexcept;
        [[nodiscard]] Texture2DView view() const noexcept;

      private:
        core::u32     texture_ = 0;
        Extent2D      extent_;
        TextureFormat format_    = TextureFormat::R8G8B8A8Srgb;
        core::u32     mip_count_ = 1;
    };

    class TextureCube {
      public:
        TextureCube()                               = default;
        TextureCube(TextureCube const &)            = delete;
        TextureCube &operator=(TextureCube const &) = delete;
        TextureCube(TextureCube &&)                 = delete;
        TextureCube &operator=(TextureCube &&)      = delete;
        ~TextureCube();

        [[nodiscard]] core::Status    create(TextureCubeDesc const &desc);
        [[nodiscard]] core::Status    createStorage(TextureCubeStorageDesc const &desc);
        void                          destroy();
        void                          bindToSlot(core::u32 texture_slot) const;
        void                          bindImageToSlot(core::u32 image_slot, core::u32 mip_level, TextureImageAccess access) const;
        [[nodiscard]] bool            isValid() const noexcept;
        [[nodiscard]] Extent2D        extent() const noexcept;
        [[nodiscard]] TextureFormat   format() const noexcept;
        [[nodiscard]] core::u32       mipCount() const noexcept;
        [[nodiscard]] TextureCubeView view() const noexcept;

      private:
        core::u32     texture_ = 0;
        Extent2D      extent_;
        TextureFormat format_    = TextureFormat::R8G8B8A8Srgb;
        core::u32     mip_count_ = 1;
    };

} // namespace delta::grfx::rhi

#endif // DELTA_GRFX_RHI_TEXTURE_HPP
