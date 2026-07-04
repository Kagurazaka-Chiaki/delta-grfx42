#include "platform/glfw/glfw_window.hpp"

#include "core/logger.hpp"
#include "platform/window.hpp"

#include <memory>
#include <string>
#include <string_view>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

namespace delta::grfx {
    namespace {

        constexpr unsigned int kOpenGlVersionName = 0x1F02;

        using GlGetStringProc = unsigned char const *(*) (unsigned int);

        void errorCallback(int error_code, char const *description) {
            DELTA_GRFX_LOG_ERROR("GLFW error {}: {}", error_code, description);
        }

    } // namespace

    struct Window::NativeWindow {
        GLFWwindow *handle = nullptr;
    };

    Window::Window() = default;

    Window::~Window() {
        destroy();
    }

    core::Status Window::create(WindowDesc desc) {
        if (native_window_ != nullptr) {
            return {};
        }

        if (desc.backend != WindowBackend::Glfw) {
            return core::fail(core::ErrorCode::UnsupportedOperation, "Only the GLFW window backend is supported.");
        }

        glfwSetErrorCallback(errorCallback);

        if (glfwInit() == GLFW_FALSE) {
            glfwSetErrorCallback(nullptr);
            return core::fail(core::ErrorCode::RuntimeError, "Failed to initialize GLFW.");
        }

        platform_initialized_ = true;

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_VISIBLE, desc.visible ? GLFW_TRUE : GLFW_FALSE);
        glfwWindowHint(GLFW_FOCUSED, desc.focused ? GLFW_TRUE : GLFW_FALSE);

        GLFWwindow *handle = glfwCreateWindow(desc.width, desc.height, desc.title.c_str(), nullptr, nullptr);
        if (handle == nullptr) {
            glfwTerminate();
            glfwSetErrorCallback(nullptr);
            platform_initialized_ = false;
            return core::fail(core::ErrorCode::RuntimeError, "Failed to create GLFW window.");
        }

        native_window_         = std::make_unique<NativeWindow>();
        native_window_->handle = handle;
        return {};
    }

    void Window::destroy() {
        if (native_window_ != nullptr) {
            glfwDestroyWindow(native_window_->handle);
            native_window_.reset();
        }

        if (platform_initialized_) {
            glfwTerminate();
            glfwSetErrorCallback(nullptr);
            platform_initialized_ = false;
        }
    }

    bool Window::isOpen() const {
        return native_window_ != nullptr && glfwWindowShouldClose(native_window_->handle) == GLFW_FALSE;
    }

    void Window::makeContextCurrent() {
        if (native_window_ != nullptr) {
            glfwMakeContextCurrent(native_window_->handle);
        }
    }

    void Window::setSwapInterval(int interval) {
        glfwSwapInterval(interval);
    }

    void Window::setTitle(std::string_view title) {
        if (native_window_ == nullptr) {
            return;
        }

        std::string const title_string(title);
        glfwSetWindowTitle(native_window_->handle, title_string.c_str());
    }

    void Window::setCursorMode(WindowCursorMode mode) {
        if (native_window_ == nullptr) {
            return;
        }

        int glfw_mode = GLFW_CURSOR_NORMAL;
        switch (mode) {
            case WindowCursorMode::Normal:
                glfw_mode = GLFW_CURSOR_NORMAL;
                break;
            case WindowCursorMode::Disabled:
                glfw_mode = GLFW_CURSOR_DISABLED;
                break;
        }

        glfwSetInputMode(native_window_->handle, GLFW_CURSOR, glfw_mode);
    }

    FramebufferSize Window::framebufferSize() const {
        if (native_window_ == nullptr) {
            return {};
        }

        FramebufferSize size;
        glfwGetFramebufferSize(native_window_->handle, &size.width, &size.height);
        return size;
    }

    ContentScale Window::contentScale() const {
        if (native_window_ == nullptr) {
            return {};
        }

        ContentScale scale;
        glfwGetWindowContentScale(native_window_->handle, &scale.x, &scale.y);
        return scale;
    }

    void Window::swapBuffers() {
        if (native_window_ != nullptr) {
            glfwSwapBuffers(native_window_->handle);
        }
    }

    void Window::pollEvents() {
        glfwPollEvents();
    }

    void *Window::openGlProcAddress(char const *name) {
        return reinterpret_cast<void *>(glfwGetProcAddress(name));
    }

    void *Window::nativeHandle() const {
        if (native_window_ == nullptr) {
            return nullptr;
        }

        return native_window_->handle;
    }

    GLFWwindow *platform::glfw::nativeWindow(Window const &window) noexcept {
        return static_cast<GLFWwindow *>(window.nativeHandle());
    }

    std::string_view platform::glfw::versionString() noexcept {
        char const *version = glfwGetVersionString();
        if (version == nullptr) {
            return "unknown";
        }

        return version;
    }

    std::string_view platform::glfw::openGlVersionString() noexcept {
        auto *get_string = reinterpret_cast<GlGetStringProc>(glfwGetProcAddress("glGetString"));
        if (get_string == nullptr) {
            return "unknown";
        }

        unsigned char const *version = get_string(kOpenGlVersionName);
        if (version == nullptr) {
            return "unknown";
        }

        return reinterpret_cast<char const *>(version);
    }

} // namespace delta::grfx
