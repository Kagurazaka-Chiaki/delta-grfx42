#include "render/server/viewport_render_target.hpp"

namespace delta::grfx::render {
    namespace {

        bool isValidSize(int width, int height) {
            return width > 0 && height > 0;
        }

    } // namespace

    ViewportRenderTarget::~ViewportRenderTarget() {
        destroy();
    }

    core::Status ViewportRenderTarget::create(int width, int height) {
        if (!isValidSize(width, height)) {
            return core::fail(core::ErrorCode::InvalidArgument, "Viewport render target size must be greater than zero.");
        }

        return render_target_.create({.width = width, .height = height});
    }

    void ViewportRenderTarget::destroy() {
        render_target_.destroy();
    }

    bool ViewportRenderTarget::resize(int width, int height) {
        if (!isValidSize(width, height)) {
            return false;
        }

        return render_target_.resize({.width = width, .height = height});
    }

    void ViewportRenderTarget::begin() {
        render_target_.begin({.red = 0.0F, .green = 0.0F, .blue = 0.0F, .alpha = 1.0F});
    }

    void ViewportRenderTarget::end() {
        render_target_.end();
    }

    void ViewportRenderTarget::presentToDefaultFramebuffer(FramebufferSize destination_size) const {
        render_target_.blitColorToDefaultFramebuffer({
            .width  = destination_size.width,
            .height = destination_size.height,
        });
    }

    core::Result<rhi::RenderTargetReadback> ViewportRenderTarget::readColorRgba8() const {
        return render_target_.readColorRgba8();
    }

    core::u32 ViewportRenderTarget::textureId() const {
        return render_target_.textureId();
    }

    rhi::Texture2DView ViewportRenderTarget::colorTextureView() const noexcept {
        return render_target_.colorTextureView();
    }

    rhi::Texture2DView ViewportRenderTarget::depthTextureView() const noexcept {
        return render_target_.depthTextureView();
    }

    FramebufferSize ViewportRenderTarget::size() const {
        rhi::Extent2D const extent = render_target_.extent();
        return {.width = extent.width, .height = extent.height};
    }

} // namespace delta::grfx::render
