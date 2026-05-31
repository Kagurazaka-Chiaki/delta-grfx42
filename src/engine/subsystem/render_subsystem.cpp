#include "engine/subsystem/render_subsystem.hpp"

#include "core/logger.hpp"
#include "engine/subsystem/asset_subsystem.hpp"
#include "engine/subsystem/window_subsystem.hpp"
#include "platform/window.hpp"
#include "render/extract/render_submission_builder.hpp"
#include "render/server/render_server.hpp"
#include "rhi/context.hpp"

namespace delta::grfx {

    core::Status RenderSubsystem::startup(RenderSubsystemDesc desc, WindowSubsystem &window, AssetSubsystem &asset) {
        DELTA_GRFX_LOG_INFO("Starting render subsystem.");

        switch (desc.backend) {
            case RenderBackend::OpenGL:
                window_ = &window;

                window_->window().makeContextCurrent();
                if (core::Status status = rhi::initialize(&Window::openGlProcAddress); !core::ok(status)) {
                    shutdown();
                    return status;
                }

                window_->window().setSwapInterval(desc.swap_interval);

                if (core::Status status =
                        server_.initialize(asset.server(), desc.shader_toolchain, desc.debug, desc.overlay);
                    !core::ok(status)) {
                    shutdown();
                    return status;
                }

                initialized_ = true;
                return {};
            case RenderBackend::Vulkan:
                DELTA_GRFX_LOG_INFO("render : vulkan unsupported");
                return core::fail(core::ErrorCode::UnsupportedOperation, "Vulkan render backend is not supported yet.");
            case RenderBackend::Soft:
                DELTA_GRFX_LOG_INFO("render : soft unsupported");
                return core::fail(core::ErrorCode::UnsupportedOperation, "Software render backend is not supported yet.");
        }

        return core::fail(core::ErrorCode::UnsupportedOperation, "Unknown render backend.");
    }

    void RenderSubsystem::shutdown() {
        server_.shutdown();

        initialized_   = false;
        window_        = nullptr;
        next_frame_id_ = 1;
    }

    void RenderSubsystem::beginFrame() {
        server_.beginFrame();
    }

    void RenderSubsystem::render(scene::World const &world) {
        if (!initialized_ || window_ == nullptr) {
            return;
        }

        render::RenderSubmissionBuilder const builder;
        render::RenderSubmission              submission = builder.build(
            render::RenderSubmissionBuildDesc{
                .frame_id                   = next_frame_id_++,
                .world                      = world,
                .viewport_requests          = server_.pendingViewportRequests(),
                .debug_options              = server_.debugOptions(),
                .overlay_options            = server_.overlayOptions(),
                .debug_texture_view_request = server_.debugTextureViewRequest(),
            }
        );
        server_.render(submission);

        FramebufferSize const framebuffer_size = window_->framebufferSize();
        rhi::clearDefaultFramebuffer(
            {.width = framebuffer_size.width, .height = framebuffer_size.height},
            {.red = 0.08F, .green = 0.10F, .blue = 0.12F, .alpha = 1.0F}
        );
    }

    void RenderSubsystem::endFrame() {
    }

    Window &RenderSubsystem::window() {
        return window_->window();
    }

    render::RenderServer &RenderSubsystem::server() noexcept {
        return server_;
    }

    render::RenderServer const &RenderSubsystem::server() const noexcept {
        return server_;
    }

} // namespace delta::grfx
