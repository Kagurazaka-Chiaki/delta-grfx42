#include "input/input_provider.hpp"

#include "core/types.hpp"
#include "input/input_snapshot.hpp"

namespace delta::grfx::input {

    ButtonState buttonState(bool previous_down, bool current_down) noexcept {
        return ButtonState{
            .down     = current_down,
            .pressed  = !previous_down && current_down,
            .released = previous_down && !current_down,
        };
    }

    InputSnapshot buildInputSnapshot(
        core::u64            frame_id,
        RawInputState const &previous,
        RawInputState const &current
    ) noexcept {
        return InputSnapshot{
            .frame_id = frame_id,
            .mouse =
                {
                        .x       = current.mouse.x,
                        .y       = current.mouse.y,
                        .delta_x = current.mouse.x - previous.mouse.x,
                        .delta_y = current.mouse.y - previous.mouse.y,
                        .wheel_y = current.mouse.wheel_y,
                        .left    = buttonState(previous.mouse.left_down, current.mouse.left_down),
                        .middle  = buttonState(previous.mouse.middle_down, current.mouse.middle_down),
                        .right   = buttonState(previous.mouse.right_down, current.mouse.right_down),
                        },
            .keyboard =
                {
                        .w = buttonState(previous.keyboard.w_down, current.keyboard.w_down),
                        .a = buttonState(previous.keyboard.a_down, current.keyboard.a_down),
                        .s = buttonState(previous.keyboard.s_down, current.keyboard.s_down),
                        .d = buttonState(previous.keyboard.d_down, current.keyboard.d_down),
                        .q = buttonState(previous.keyboard.q_down, current.keyboard.q_down),
                        .e = buttonState(previous.keyboard.e_down, current.keyboard.e_down),
                        .z = buttonState(previous.keyboard.z_down, current.keyboard.z_down),
                        .y = buttonState(previous.keyboard.y_down, current.keyboard.y_down),
                        },
            .modifiers = current.modifiers,
        };
    }

} // namespace delta::grfx::input
