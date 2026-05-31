#include "platform/glfw/glfw_input_provider.hpp"

#include "input/input_provider.hpp"
#include "platform/glfw/glfw_window.hpp"
#include "platform/window.hpp"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

namespace delta::grfx::input {
    namespace {

        GlfwInputProvider *active_provider = nullptr;

        [[nodiscard]] bool glfwButtonDown(GLFWwindow *window, int button) noexcept {
            return glfwGetMouseButton(window, button) == GLFW_PRESS;
        }

        [[nodiscard]] bool glfwKeyDown(GLFWwindow *window, int key) noexcept {
            return glfwGetKey(window, key) == GLFW_PRESS;
        }

    } // namespace

    GlfwInputProvider::GlfwInputProvider(Window &window)
        : window_(platform::glfw::nativeWindow(window)) {
        if (window_ != nullptr) {
            active_provider           = this;
            previous_scroll_callback_ = glfwSetScrollCallback(window_, &GlfwInputProvider::scrollCallback);
        }
    }

    GlfwInputProvider::~GlfwInputProvider() {
        if (window_ != nullptr && active_provider == this) {
            glfwSetScrollCallback(window_, previous_scroll_callback_);
            active_provider = nullptr;
        }
    }

    RawInputState GlfwInputProvider::sample() {
        if (window_ == nullptr) {
            return {};
        }

        double mouse_x = 0.0;
        double mouse_y = 0.0;
        glfwGetCursorPos(window_, &mouse_x, &mouse_y);

        float const wheel_y   = accumulated_scroll_y_;
        accumulated_scroll_y_ = 0.0F;

        RawInputState state{};
        state.mouse.x           = static_cast<float>(mouse_x);
        state.mouse.y           = static_cast<float>(mouse_y);
        state.mouse.wheel_y     = wheel_y;
        state.mouse.left_down   = glfwButtonDown(window_, GLFW_MOUSE_BUTTON_LEFT);
        state.mouse.middle_down = glfwButtonDown(window_, GLFW_MOUSE_BUTTON_MIDDLE);
        state.mouse.right_down  = glfwButtonDown(window_, GLFW_MOUSE_BUTTON_RIGHT);
        state.keyboard.w_down   = glfwKeyDown(window_, GLFW_KEY_W);
        state.keyboard.a_down   = glfwKeyDown(window_, GLFW_KEY_A);
        state.keyboard.s_down   = glfwKeyDown(window_, GLFW_KEY_S);
        state.keyboard.d_down   = glfwKeyDown(window_, GLFW_KEY_D);
        state.keyboard.q_down   = glfwKeyDown(window_, GLFW_KEY_Q);
        state.keyboard.e_down   = glfwKeyDown(window_, GLFW_KEY_E);
        state.keyboard.z_down   = glfwKeyDown(window_, GLFW_KEY_Z);
        state.keyboard.y_down   = glfwKeyDown(window_, GLFW_KEY_Y);
        state.modifiers.shift   = glfwKeyDown(window_, GLFW_KEY_LEFT_SHIFT) || glfwKeyDown(window_, GLFW_KEY_RIGHT_SHIFT);
        state.modifiers.ctrl    = glfwKeyDown(window_, GLFW_KEY_LEFT_CONTROL) || glfwKeyDown(window_, GLFW_KEY_RIGHT_CONTROL);
        state.modifiers.alt     = glfwKeyDown(window_, GLFW_KEY_LEFT_ALT) || glfwKeyDown(window_, GLFW_KEY_RIGHT_ALT);
        state.modifiers.super   = glfwKeyDown(window_, GLFW_KEY_LEFT_SUPER) || glfwKeyDown(window_, GLFW_KEY_RIGHT_SUPER);
        return state;
    }

    void GlfwInputProvider::scrollCallback(GLFWwindow *window, double x_offset, double y_offset) {
        if (active_provider != nullptr) {
            active_provider->accumulated_scroll_y_ += static_cast<float>(y_offset);
            if (active_provider->previous_scroll_callback_ != nullptr) {
                active_provider->previous_scroll_callback_(window, x_offset, y_offset);
            }
        }
    }

} // namespace delta::grfx::input
