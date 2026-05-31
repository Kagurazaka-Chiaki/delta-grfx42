#include "engine/subsystem/window_subsystem.hpp"

#include "core/logger.hpp"
#include "platform/glfw/glfw_window.hpp"
#include "platform/window.hpp"

#include <string_view>
#include <utility>

namespace delta::grfx {

    core::Status WindowSubsystem::startup(WindowDesc desc) {
        DELTA_GRFX_LOG_INFO("Starting window subsystem.");

        switch (desc.backend) {
            case WindowBackend::Glfw:
                if (core::Status status = window_.create(std::move(desc)); !core::ok(status)) {
                    return status;
                }

                DELTA_GRFX_LOG_INFO("window : glfw {}", platform::glfw::versionString());
                return {};
            case WindowBackend::Sdl3:
                DELTA_GRFX_LOG_INFO("window : sdl3 unsupported");
                return core::fail(core::ErrorCode::UnsupportedOperation, "SDL3 window backend is not supported yet.");
        }

        return core::fail(core::ErrorCode::UnsupportedOperation, "Unknown window backend.");
    }

    void WindowSubsystem::shutdown() {
        window_.destroy();
    }

    bool WindowSubsystem::isOpen() const {
        return window_.isOpen();
    }

    void WindowSubsystem::pollEvents() {
        Window::pollEvents();
    }

    void WindowSubsystem::setTitle(std::string_view title) {
        window_.setTitle(title);
    }

    void WindowSubsystem::swapBuffers() {
        window_.swapBuffers();
    }

    FramebufferSize WindowSubsystem::framebufferSize() const {
        return window_.framebufferSize();
    }

    Window &WindowSubsystem::window() {
        return window_;
    }

} // namespace delta::grfx
