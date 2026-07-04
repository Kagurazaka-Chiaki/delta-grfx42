#include "render/server/viewport_render_target.hpp"

#include "render/draw/tone_map_draw.hpp"

#include <utility>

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

        core::Status scene_status = scene_target_.create(
            {
                .extent       = {.width = width, .height = height},
                .color_format = rhi::TextureFormat::R16G16B16A16Float,
        }
        );
        if (!core::ok(scene_status)) {
            destroy();
            return core::fail(scene_status.error());
        }

        core::Status display_status = display_target_.create(
            {
                .extent       = {.width = width, .height = height},
                .color_format = rhi::TextureFormat::R8G8B8A8Srgb,
        }
        );
        if (!core::ok(display_status)) {
            destroy();
            return core::fail(display_status.error());
        }

        return {};
    }

    void ViewportRenderTarget::destroy() {
        display_target_.destroy();
        scene_target_.destroy();
    }

    bool ViewportRenderTarget::resize(int width, int height) {
        if (!isValidSize(width, height)) {
            return false;
        }

        bool const scene_resized = scene_target_.resize(
            {
                .extent       = {.width = width, .height = height},
                .color_format = rhi::TextureFormat::R16G16B16A16Float,
        }
        );
        bool const display_resized = display_target_.resize(
            {
                .extent       = {.width = width, .height = height},
                .color_format = rhi::TextureFormat::R8G8B8A8Srgb,
        }
        );
        return scene_resized && display_resized;
    }

    void ViewportRenderTarget::begin() {
        scene_target_.begin({.red = 0.0F, .green = 0.0F, .blue = 0.0F, .alpha = 1.0F});
    }

    void ViewportRenderTarget::end() {
        scene_target_.end();
    }

    void ViewportRenderTarget::resolveToDisplay(ToneMapDraw &tone_map_draw) {
        display_target_.begin({.red = 0.0F, .green = 0.0F, .blue = 0.0F, .alpha = 1.0F});
        tone_map_draw.draw(scene_target_.colorTextureView(), display_target_.extent(), 0.0F);
        display_target_.end();
    }

    void ViewportRenderTarget::presentToDefaultFramebuffer(FramebufferSize destination_size) const {
        display_target_.blitColorToDefaultFramebuffer({
            .width  = destination_size.width,
            .height = destination_size.height,
        });
    }

    core::Result<RenderTargetReadback> ViewportRenderTarget::readColorRgba8() const {
        core::Result<rhi::RenderTargetReadback> readback = display_target_.readColorRgba8();
        if (!core::ok(readback)) {
            return core::fail(readback.error());
        }

        return RenderTargetReadback{
            .extent       = readback->extent,
            .encoding     = color::kSrgbEncoding,
            .pixels_rgba8 = std::move(readback->pixels_rgba8),
        };
    }

    core::u32 ViewportRenderTarget::textureId() const {
        return display_target_.textureId();
    }

    rhi::Texture2DView ViewportRenderTarget::colorTextureView() const noexcept {
        return display_target_.colorTextureView();
    }

    rhi::Texture2DView ViewportRenderTarget::sceneColorTextureView() const noexcept {
        return scene_target_.colorTextureView();
    }

    rhi::Texture2DView ViewportRenderTarget::depthTextureView() const noexcept {
        return scene_target_.depthTextureView();
    }

    FramebufferSize ViewportRenderTarget::size() const {
        rhi::Extent2D const extent = display_target_.extent();
        return {.width = extent.width, .height = extent.height};
    }

} // namespace delta::grfx::render
