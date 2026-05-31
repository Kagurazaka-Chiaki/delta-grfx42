#ifndef DELTA_GRFX_INPUT_INPUT_SNAPSHOT_HPP
#define DELTA_GRFX_INPUT_INPUT_SNAPSHOT_HPP

#include "core/types.hpp"

namespace delta::grfx::input {

    struct ButtonState {
        bool down     = false;
        bool pressed  = false;
        bool released = false;
    };

    struct KeyboardModifiers {
        bool shift = false;
        bool ctrl  = false;
        bool alt   = false;
        bool super = false;
    };

    struct MouseSnapshot {
        float x       = 0.0F;
        float y       = 0.0F;
        float delta_x = 0.0F;
        float delta_y = 0.0F;
        float wheel_y = 0.0F;

        ButtonState left;
        ButtonState middle;
        ButtonState right;
    };

    struct KeyboardSnapshot {
        ButtonState w;
        ButtonState a;
        ButtonState s;
        ButtonState d;
        ButtonState q;
        ButtonState e;
        ButtonState z;
        ButtonState y;
    };

    struct InputSnapshot {
        core::u64 frame_id = 0;

        MouseSnapshot     mouse;
        KeyboardSnapshot  keyboard;
        KeyboardModifiers modifiers;
    };

} // namespace delta::grfx::input

#endif // DELTA_GRFX_INPUT_INPUT_SNAPSHOT_HPP
