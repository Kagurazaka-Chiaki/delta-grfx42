#ifndef DELTA_GRFX_PLATFORM_GLFW_GLFW_WINDOW_HPP
#define DELTA_GRFX_PLATFORM_GLFW_GLFW_WINDOW_HPP

#include <string_view>

struct GLFWwindow;

namespace delta::grfx {

    class Window;

    namespace platform::glfw {

        [[nodiscard]] GLFWwindow      *nativeWindow(Window const &window) noexcept;
        [[nodiscard]] std::string_view versionString() noexcept;
        [[nodiscard]] std::string_view openGlVersionString() noexcept;

    } // namespace platform::glfw

} // namespace delta::grfx

#endif // DELTA_GRFX_PLATFORM_GLFW_GLFW_WINDOW_HPP
