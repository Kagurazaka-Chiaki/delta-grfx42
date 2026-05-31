#include "rhi/render_target.hpp"

#include "core/types.hpp"
#include "rhi/types.hpp"

#include <glad/glad.h>

#include <algorithm>
#include <utility>
#include <vector>

namespace delta::grfx::rhi {
    namespace {

        bool isValidExtent(Extent2D extent) {
            return extent.width > 0 && extent.height > 0;
        }

    } // namespace

    RenderTarget::~RenderTarget() {
        destroy();
    }

    core::Status RenderTarget::create(Extent2D extent) {
        if (!isValidExtent(extent)) {
            return core::fail(core::ErrorCode::InvalidArgument, "Render target extent must be greater than zero.");
        }

        destroy();

        GLint previous_framebuffer = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previous_framebuffer);

        glGenFramebuffers(1, &framebuffer_);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);

        glGenTextures(1, &color_texture_);
        glBindTexture(GL_TEXTURE_2D, color_texture_);
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_SRGB8_ALPHA8,
            extent.width,
            extent.height,
            0,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            nullptr
        );
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color_texture_, 0);

        glGenTextures(1, &depth_texture_);
        glBindTexture(GL_TEXTURE_2D, depth_texture_);
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_DEPTH_COMPONENT24,
            extent.width,
            extent.height,
            0,
            GL_DEPTH_COMPONENT,
            GL_UNSIGNED_INT,
            nullptr
        );
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(
            GL_FRAMEBUFFER,
            GL_DEPTH_ATTACHMENT,
            GL_TEXTURE_2D,
            depth_texture_,
            0
        );

        bool const is_complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;

        glBindTexture(GL_TEXTURE_2D, 0);
        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previous_framebuffer));

        if (!is_complete) {
            destroy();
            return core::fail(core::ErrorCode::RuntimeError, "OpenGL framebuffer is incomplete.");
        }

        extent_ = extent;
        return {};
    }

    void RenderTarget::destroy() {
        if (depth_texture_ != 0) {
            glDeleteTextures(1, &depth_texture_);
            depth_texture_ = 0;
        }

        if (color_texture_ != 0) {
            glDeleteTextures(1, &color_texture_);
            color_texture_ = 0;
        }

        if (framebuffer_ != 0) {
            glDeleteFramebuffers(1, &framebuffer_);
            framebuffer_ = 0;
        }

        extent_ = {};
    }

    bool RenderTarget::resize(Extent2D extent) {
        if (!isValidExtent(extent)) {
            return false;
        }

        if (framebuffer_ != 0 && extent_.width == extent.width && extent_.height == extent.height) {
            return true;
        }

        return core::ok(create(extent));
    }

    void RenderTarget::begin(ClearColor clear_color) {
        if (framebuffer_ == 0) {
            return;
        }

        GLint previous_framebuffer = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previous_framebuffer);
        previous_framebuffer_ = previous_framebuffer;

        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
        glViewport(0, 0, extent_.width, extent_.height);
        glClearColor(clear_color.red, clear_color.green, clear_color.blue, clear_color.alpha);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    }

    void RenderTarget::end() {
        if (framebuffer_ == 0) {
            return;
        }

        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previous_framebuffer_));
    }

    void RenderTarget::blitColorToDefaultFramebuffer(Extent2D destination_extent) const {
        if (framebuffer_ == 0 || !isValidExtent(extent_) || !isValidExtent(destination_extent)) {
            return;
        }

        GLint previous_read_framebuffer = 0;
        GLint previous_draw_framebuffer = 0;
        GLint previous_viewport[4]      = {};
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previous_read_framebuffer);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previous_draw_framebuffer);
        glGetIntegerv(GL_VIEWPORT, previous_viewport);

        glBindFramebuffer(GL_READ_FRAMEBUFFER, framebuffer_);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glViewport(0, 0, destination_extent.width, destination_extent.height);
        glBlitFramebuffer(
            0,
            0,
            extent_.width,
            extent_.height,
            0,
            0,
            destination_extent.width,
            destination_extent.height,
            GL_COLOR_BUFFER_BIT,
            GL_LINEAR
        );

        glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(previous_read_framebuffer));
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(previous_draw_framebuffer));
        glViewport(previous_viewport[0], previous_viewport[1], previous_viewport[2], previous_viewport[3]);
    }

    core::Result<RenderTargetReadback> RenderTarget::readColorRgba8() const {
        if (framebuffer_ == 0 || !isValidExtent(extent_)) {
            return core::fail(core::ErrorCode::RuntimeError, "Render target is not available for readback.");
        }

        GLint previous_framebuffer    = 0;
        GLint previous_pack_alignment = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previous_framebuffer);
        glGetIntegerv(GL_PACK_ALIGNMENT, &previous_pack_alignment);

        std::vector<core::u8> bottom_left_pixels(
            static_cast<core::usize>(extent_.width) * static_cast<core::usize>(extent_.height) * 4U
        );
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(
            0,
            0,
            extent_.width,
            extent_.height,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            bottom_left_pixels.data()
        );

        glPixelStorei(GL_PACK_ALIGNMENT, previous_pack_alignment);
        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previous_framebuffer));

        std::vector<core::u8> top_left_pixels(bottom_left_pixels.size());
        core::usize const     row_size = static_cast<core::usize>(extent_.width) * 4U;
        for (core::i32 row = 0; row < extent_.height; ++row) {
            core::usize const src_offset = static_cast<core::usize>(extent_.height - 1 - row) * row_size;
            core::usize const dst_offset = static_cast<core::usize>(row) * row_size;
            std::copy_n(bottom_left_pixels.data() + src_offset, row_size, top_left_pixels.data() + dst_offset);
        }

        return RenderTargetReadback{
            .extent       = extent_,
            .encoding     = color::kSrgbEncoding,
            .pixels_rgba8 = std::move(top_left_pixels),
        };
    }

    core::u32 RenderTarget::textureId() const {
        return color_texture_;
    }

    Texture2DView RenderTarget::colorTextureView() const noexcept {
        return Texture2DView{
            .texture_id = color_texture_,
            .extent     = extent_,
            .format     = TextureFormat::R8G8B8A8Srgb,
        };
    }

    Texture2DView RenderTarget::depthTextureView() const noexcept {
        return Texture2DView{
            .texture_id = depth_texture_,
            .extent     = extent_,
            .format     = TextureFormat::D24Unorm,
        };
    }

    Extent2D RenderTarget::extent() const {
        return extent_;
    }

} // namespace delta::grfx::rhi
