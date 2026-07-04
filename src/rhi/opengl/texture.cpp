#include "rhi/texture.hpp"

#include "core/types.hpp"
#include "rhi/texture_transform.hpp"

#include <glad/glad.h>

#include <algorithm>
#include <array>

namespace delta::grfx::rhi {
    namespace {

        struct OpenGLTextureFormatDesc {
            GLint  internal_format = GL_SRGB8_ALPHA8;
            GLenum external_format = GL_RGBA;
            GLenum pixel_type      = GL_UNSIGNED_BYTE;
        };

        [[nodiscard]] OpenGLTextureFormatDesc textureFormatToOpenGL(TextureFormat format) noexcept {
            switch (format) {
                case TextureFormat::Unknown:
                    return {};
                case TextureFormat::R8G8B8A8Srgb:
                    return {
                        .internal_format = GL_SRGB8_ALPHA8,
                        .external_format = GL_RGBA,
                        .pixel_type      = GL_UNSIGNED_BYTE,
                    };
                case TextureFormat::R8G8B8A8Unorm:
                    return {
                        .internal_format = GL_RGBA8,
                        .external_format = GL_RGBA,
                        .pixel_type      = GL_UNSIGNED_BYTE,
                    };
                case TextureFormat::R16G16B16A16Float:
                    return {
                        .internal_format = GL_RGBA16F,
                        .external_format = GL_RGBA,
                        .pixel_type      = GL_HALF_FLOAT,
                    };
                case TextureFormat::D24Unorm:
                    return {
                        .internal_format = GL_DEPTH_COMPONENT24,
                        .external_format = GL_DEPTH_COMPONENT,
                        .pixel_type      = GL_UNSIGNED_INT,
                    };
                case TextureFormat::D24UnormS8:
                    return {
                        .internal_format = GL_DEPTH24_STENCIL8,
                        .external_format = GL_DEPTH_STENCIL,
                        .pixel_type      = GL_UNSIGNED_INT_24_8,
                    };
            }
            return {};
        }

        [[nodiscard]] GLenum textureImageAccessToOpenGL(TextureImageAccess access) noexcept {
            switch (access) {
                case TextureImageAccess::ReadOnly:
                    return GL_READ_ONLY;
                case TextureImageAccess::WriteOnly:
                    return GL_WRITE_ONLY;
                case TextureImageAccess::ReadWrite:
                    return GL_READ_WRITE;
            }
            return GL_READ_ONLY;
        }

        inline constexpr std::array<GLenum, 6> kSkyboxFaceTargets{
            GL_TEXTURE_CUBE_MAP_POSITIVE_X,
            GL_TEXTURE_CUBE_MAP_NEGATIVE_X,
            GL_TEXTURE_CUBE_MAP_POSITIVE_Y,
            GL_TEXTURE_CUBE_MAP_NEGATIVE_Y,
            GL_TEXTURE_CUBE_MAP_NEGATIVE_Z,
            GL_TEXTURE_CUBE_MAP_POSITIVE_Z,
        };

        [[nodiscard]] TextureUploadPixels texture2DUploadPixels(
            TextureFormat      format,
            void const        *pixels,
            core::i32          width,
            core::i32          height,
            TextureD4Transform transform
        ) {
            return (format == TextureFormat::R8G8B8A8Srgb || format == TextureFormat::R8G8B8A8Unorm) &&
                           pixels != nullptr
                     ? transformedTextureUploadPixels(pixels, width, height, transform)
                     : TextureUploadPixels{.source = pixels, .width = width, .height = height, .storage = {}};
        }

        void uploadTexture2DMip(
            GLenum                     target,
            core::i32                  level,
            OpenGLTextureFormatDesc    format,
            TextureUploadPixels const &upload_pixels
        ) {
            glTexImage2D(
                target,
                level,
                format.internal_format,
                upload_pixels.width,
                upload_pixels.height,
                0,
                format.external_format,
                format.pixel_type,
                upload_pixels.data()
            );
        }

    } // namespace

    Texture2D::~Texture2D() {
        destroy();
    }

    void Texture2DView::bindToSlot(core::u32 texture_slot) const {
        if (!isValid()) {
            return;
        }

        glActiveTexture(GL_TEXTURE0 + texture_slot);
        glBindTexture(GL_TEXTURE_2D, texture_id);
    }

    void TextureCubeView::bindToSlot(core::u32 texture_slot) const {
        if (!isValid()) {
            return;
        }

        glActiveTexture(GL_TEXTURE0 + texture_slot);
        glBindTexture(GL_TEXTURE_CUBE_MAP, texture_id);
    }

    core::Status Texture2D::create(Texture2DDesc const &desc) {
        if (!isValidTexture2DDesc(desc)) {
            return core::fail(core::ErrorCode::InvalidArgument, "Texture2D descriptor is incomplete or unsupported.");
        }

        destroy();

        glGenTextures(1, &texture_);
        glBindTexture(GL_TEXTURE_2D, texture_);
        OpenGLTextureFormatDesc const format = textureFormatToOpenGL(desc.format);
        TextureUploadPixels const     upload_pixels =
            texture2DUploadPixels(desc.format, desc.pixels, desc.width, desc.height, desc.transform);
        uploadTexture2DMip(GL_TEXTURE_2D, 0, format, upload_pixels);

        for (core::usize index = 0; index < desc.additional_mips.size(); ++index) {
            Texture2DMipDesc const   &mip = desc.additional_mips[index];
            TextureUploadPixels const mip_pixels =
                texture2DUploadPixels(desc.format, mip.pixels, mip.width, mip.height, mip.transform);
            uploadTexture2DMip(GL_TEXTURE_2D, static_cast<core::i32>(index + 1U), format, mip_pixels);
        }
        if (desc.generate_mips) {
            glGenerateMipmap(GL_TEXTURE_2D);
        }

        bool const   is_depth_format = isDepthTextureFormat(desc.format) || isDepthStencilTextureFormat(desc.format);
        bool const   has_mips        = desc.generate_mips || !desc.additional_mips.empty();
        GLenum const min_filter      = is_depth_format ? GL_NEAREST : (has_mips ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
        GLenum const mag_filter      = is_depth_format ? GL_NEAREST : GL_LINEAR;
        GLenum const wrap            = is_depth_format ? GL_CLAMP_TO_EDGE : GL_REPEAT;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min_filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mag_filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, static_cast<GLint>(texture2DDescMipCount(desc) - 1U));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
        glBindTexture(GL_TEXTURE_2D, 0);

        extent_    = Extent2D{.width = upload_pixels.width, .height = upload_pixels.height};
        format_    = desc.format;
        mip_count_ = texture2DDescMipCount(desc);
        return {};
    }

    void Texture2D::destroy() {
        if (texture_ != 0) {
            glDeleteTextures(1, &texture_);
            texture_ = 0;
        }
        extent_    = {};
        format_    = TextureFormat::R8G8B8A8Srgb;
        mip_count_ = 1;
    }

    bool Texture2D::copyFrom(Texture2DView source) {
        if (!isValid() || !source.isValid() || source.format != format_ || source.extent.width != extent_.width ||
            source.extent.height != extent_.height) {
            return false;
        }

        glCopyImageSubData(
            source.texture_id,
            GL_TEXTURE_2D,
            0,
            0,
            0,
            0,
            texture_,
            GL_TEXTURE_2D,
            0,
            0,
            0,
            0,
            extent_.width,
            extent_.height,
            1
        );
        return true;
    }

    void Texture2D::bindToSlot(core::u32 texture_slot) const {
        if (!isValid()) {
            return;
        }

        glActiveTexture(GL_TEXTURE0 + texture_slot);
        glBindTexture(GL_TEXTURE_2D, texture_);
    }

    bool Texture2D::isValid() const noexcept {
        return texture_ != 0 && extent_.width > 0 && extent_.height > 0;
    }

    Extent2D Texture2D::extent() const noexcept {
        return extent_;
    }

    TextureFormat Texture2D::format() const noexcept {
        return format_;
    }

    core::u32 Texture2D::mipCount() const noexcept {
        return mip_count_;
    }

    Texture2DView Texture2D::view() const noexcept {
        return Texture2DView{
            .texture_id = texture_,
            .extent     = extent_,
            .format     = format_,
            .mip_count  = mip_count_,
        };
    }

    TextureCube::~TextureCube() {
        destroy();
    }

    core::Status TextureCube::create(TextureCubeDesc const &desc) {
        if (!isValidTextureCubeDesc(desc)) {
            return core::fail(core::ErrorCode::InvalidArgument, "TextureCube descriptor is incomplete or unsupported.");
        }

        destroy();

        glGenTextures(1, &texture_);
        glBindTexture(GL_TEXTURE_CUBE_MAP, texture_);
        OpenGLTextureFormatDesc const format = textureFormatToOpenGL(desc.format);
        for (core::usize index = 0; index < desc.faces.size(); ++index) {
            TextureCubeFaceDesc const &face = desc.faces[index];
            TextureUploadPixels const  upload_pixels =
                texture2DUploadPixels(desc.format, face.pixels, face.width, face.height, face.transform);
            uploadTexture2DMip(kSkyboxFaceTargets[index], 0, format, upload_pixels);
        }
        for (core::usize mip_index = 0; mip_index < desc.additional_mips.size(); ++mip_index) {
            for (core::usize face_index = 0; face_index < desc.additional_mips[mip_index].faces.size(); ++face_index) {
                TextureCubeFaceDesc const &face = desc.additional_mips[mip_index].faces[face_index];
                TextureUploadPixels const  upload_pixels =
                    texture2DUploadPixels(desc.format, face.pixels, face.width, face.height, face.transform);
                uploadTexture2DMip(kSkyboxFaceTargets[face_index], static_cast<core::i32>(mip_index + 1U), format, upload_pixels);
            }
        }
        bool const has_mips = !desc.additional_mips.empty();
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, has_mips ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_BASE_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, static_cast<GLint>(textureCubeDescMipCount(desc) - 1U));
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

        TextureCubeFaceDesc const &first = desc.faces.front();
        extent_                          = transformedTextureFaceExtent(first);
        format_                          = desc.format;
        mip_count_                       = textureCubeDescMipCount(desc);
        return {};
    }

    core::Status TextureCube::createStorage(TextureCubeStorageDesc const &desc) {
        if (!isValidTextureCubeStorageDesc(desc)) {
            return core::fail(core::ErrorCode::InvalidArgument, "TextureCube storage descriptor is incomplete or unsupported.");
        }

        destroy();

        glGenTextures(1, &texture_);
        glBindTexture(GL_TEXTURE_CUBE_MAP, texture_);
        OpenGLTextureFormatDesc const format = textureFormatToOpenGL(desc.format);
        glTexStorage2D(
            GL_TEXTURE_CUBE_MAP,
            static_cast<GLsizei>(desc.mip_count),
            format.internal_format,
            desc.size,
            desc.size
        );
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, desc.mip_count > 1U ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_BASE_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, static_cast<GLint>(desc.mip_count - 1U));
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

        extent_    = Extent2D{.width = desc.size, .height = desc.size};
        format_    = desc.format;
        mip_count_ = desc.mip_count;
        return {};
    }

    void TextureCube::destroy() {
        if (texture_ != 0) {
            glDeleteTextures(1, &texture_);
            texture_ = 0;
        }
        extent_    = {};
        format_    = TextureFormat::R8G8B8A8Srgb;
        mip_count_ = 1;
    }

    void TextureCube::bindToSlot(core::u32 texture_slot) const {
        if (!isValid()) {
            return;
        }

        glActiveTexture(GL_TEXTURE0 + texture_slot);
        glBindTexture(GL_TEXTURE_CUBE_MAP, texture_);
    }

    void TextureCube::bindImageToSlot(core::u32 image_slot, core::u32 mip_level, TextureImageAccess access) const {
        if (!isValid() || mip_level >= mip_count_) {
            return;
        }

        OpenGLTextureFormatDesc const format = textureFormatToOpenGL(format_);
        glBindImageTexture(
            image_slot,
            texture_,
            static_cast<GLint>(mip_level),
            GL_TRUE,
            0,
            textureImageAccessToOpenGL(access),
            format.internal_format
        );
    }

    bool TextureCube::isValid() const noexcept {
        return texture_ != 0 && extent_.width > 0 && extent_.height > 0;
    }

    Extent2D TextureCube::extent() const noexcept {
        return extent_;
    }

    TextureFormat TextureCube::format() const noexcept {
        return format_;
    }

    core::u32 TextureCube::mipCount() const noexcept {
        return mip_count_;
    }

    TextureCubeView TextureCube::view() const noexcept {
        return TextureCubeView{
            .texture_id = texture_,
            .extent     = extent_,
            .format     = format_,
            .mip_count  = mip_count_,
        };
    }

} // namespace delta::grfx::rhi
