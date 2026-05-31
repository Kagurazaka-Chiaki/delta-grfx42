#ifndef DELTA_GRFX_INPUT_INPUT_PROVIDER_HPP
#define DELTA_GRFX_INPUT_INPUT_PROVIDER_HPP

#include "input/input_snapshot.hpp"

namespace delta::grfx::input {

    struct RawMouseState {
        float x       = 0.0F;
        float y       = 0.0F;
        float wheel_y = 0.0F;

        bool left_down   = false;
        bool middle_down = false;
        bool right_down  = false;
    };

    struct RawKeyboardState {
        bool w_down = false;
        bool a_down = false;
        bool s_down = false;
        bool d_down = false;
        bool q_down = false;
        bool e_down = false;
        bool z_down = false;
        bool y_down = false;
    };

    struct RawInputState {
        RawMouseState     mouse;
        RawKeyboardState  keyboard;
        KeyboardModifiers modifiers;
    };

    class InputProvider {
      public:
        virtual ~InputProvider() = default;

        [[nodiscard]] virtual RawInputState sample() = 0;
    };

    [[nodiscard]] ButtonState   buttonState(bool previous_down, bool current_down) noexcept;
    [[nodiscard]] InputSnapshot buildInputSnapshot(
        core::u64            frame_id,
        RawInputState const &previous,
        RawInputState const &current
    ) noexcept;

} // namespace delta::grfx::input

#endif // DELTA_GRFX_INPUT_INPUT_PROVIDER_HPP
