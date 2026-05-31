#ifndef DELTA_GRFX_PLATFORM_GLFW_GLFW_INPUT_PROVIDER_HPP
#define DELTA_GRFX_PLATFORM_GLFW_GLFW_INPUT_PROVIDER_HPP

#include "input/input_provider.hpp"

struct GLFWwindow;

namespace delta::grfx {

    class Window;

    namespace input {

        class GlfwInputProvider : public InputProvider {
          public:
            explicit GlfwInputProvider(Window &window);
            GlfwInputProvider(GlfwInputProvider const &)            = delete;
            GlfwInputProvider &operator=(GlfwInputProvider const &) = delete;
            GlfwInputProvider(GlfwInputProvider &&)                 = delete;
            GlfwInputProvider &operator=(GlfwInputProvider &&)      = delete;
            ~GlfwInputProvider() override;

            [[nodiscard]] RawInputState sample() override;

          private:
            using ScrollCallback = void (*)(GLFWwindow *, double, double);

            static void scrollCallback(GLFWwindow *window, double x_offset, double y_offset);

            GLFWwindow    *window_                   = nullptr;
            ScrollCallback previous_scroll_callback_ = nullptr;
            float          accumulated_scroll_y_     = 0.0F;
        };

    } // namespace input

} // namespace delta::grfx

#endif // DELTA_GRFX_PLATFORM_GLFW_GLFW_INPUT_PROVIDER_HPP
