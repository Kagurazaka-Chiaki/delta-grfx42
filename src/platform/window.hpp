#ifndef DELTA_GRFX_PLATFORM_WINDOW_HPP
#define DELTA_GRFX_PLATFORM_WINDOW_HPP

#include "core/result.hpp"

#include <memory>
#include <string>
#include <string_view>

namespace delta::grfx {

    enum class WindowBackend {
        Glfw,
        Sdl3,
    };

    struct WindowDesc {
        WindowBackend backend = WindowBackend::Glfw;
        int           width   = 2560;
        int           height  = 1440;
        std::string   title   = "Delta GRFX 02";
        bool          visible = true;
        bool          focused = true;
    };

    struct FramebufferSize {
        int width  = 0;
        int height = 0;
    };

    struct ContentScale {
        float x = 1.0F;
        float y = 1.0F;
    };

    enum class WindowCursorMode {
        Normal,
        Disabled,
    };

    class Window {
      public:
        Window();
        Window(Window const &)            = delete;
        Window &operator=(Window const &) = delete;
        Window(Window &&)                 = delete;
        Window &operator=(Window &&)      = delete;
        ~Window();

        core::Status create(WindowDesc desc);
        void         destroy();

        bool isOpen() const;
        void makeContextCurrent();
        void setSwapInterval(int interval);
        void setTitle(std::string_view title);
        void setCursorMode(WindowCursorMode mode);

        FramebufferSize framebufferSize() const;
        ContentScale    contentScale() const;

        void         swapBuffers();
        static void  pollEvents();
        static void *openGlProcAddress(char const *name);
        void        *nativeHandle() const;

      private:
        struct NativeWindow;

        std::unique_ptr<NativeWindow> native_window_;
        bool                          platform_initialized_ = false;
    };

} // namespace delta::grfx

#endif // DELTA_GRFX_PLATFORM_WINDOW_HPP
