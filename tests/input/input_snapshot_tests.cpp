#include "input/input_provider.hpp"
#include "input/input_snapshot.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::input {
    namespace {

        TEST_CASE("button state reports press and release edges") {
            ButtonState const pressed = buttonState(false, true);
            CHECK(pressed.down);
            CHECK(pressed.pressed);
            CHECK(!pressed.released);

            ButtonState const held = buttonState(true, true);
            CHECK(held.down);
            CHECK(!held.pressed);
            CHECK(!held.released);

            ButtonState const released = buttonState(true, false);
            CHECK(!released.down);
            CHECK(!released.pressed);
            CHECK(released.released);
        }

        TEST_CASE("input snapshot derives mouse delta and button edges") {
            RawInputState previous{};
            previous.mouse.x         = 10.0F;
            previous.mouse.y         = 20.0F;
            previous.mouse.left_down = false;

            RawInputState current{};
            current.mouse.x         = 14.0F;
            current.mouse.y         = 18.0F;
            current.mouse.wheel_y   = 2.0F;
            current.mouse.left_down = true;

            InputSnapshot const snapshot = buildInputSnapshot(7, previous, current);

            CHECK(snapshot.frame_id == 7U);
            CHECK(snapshot.mouse.x == doctest::Approx(14.0F));
            CHECK(snapshot.mouse.y == doctest::Approx(18.0F));
            CHECK(snapshot.mouse.delta_x == doctest::Approx(4.0F));
            CHECK(snapshot.mouse.delta_y == doctest::Approx(-2.0F));
            CHECK(snapshot.mouse.wheel_y == doctest::Approx(2.0F));
            CHECK(snapshot.mouse.left.down);
            CHECK(snapshot.mouse.left.pressed);
            CHECK(!snapshot.mouse.left.released);
        }

        TEST_CASE("input snapshot carries modifiers and shortcut keys") {
            RawInputState previous{};
            RawInputState current{};
            current.keyboard.w_down = true;
            current.keyboard.a_down = true;
            current.keyboard.s_down = true;
            current.keyboard.d_down = true;
            current.keyboard.q_down = true;
            current.keyboard.e_down = true;
            current.keyboard.z_down = true;
            current.keyboard.y_down = true;
            current.modifiers.ctrl  = true;
            current.modifiers.shift = true;

            InputSnapshot const snapshot = buildInputSnapshot(3, previous, current);

            CHECK(snapshot.keyboard.w.down);
            CHECK(snapshot.keyboard.w.pressed);
            CHECK(snapshot.keyboard.a.down);
            CHECK(snapshot.keyboard.s.down);
            CHECK(snapshot.keyboard.d.down);
            CHECK(snapshot.keyboard.q.down);
            CHECK(snapshot.keyboard.e.down);
            CHECK(snapshot.keyboard.z.down);
            CHECK(snapshot.keyboard.z.pressed);
            CHECK(snapshot.keyboard.y.down);
            CHECK(snapshot.keyboard.y.pressed);
            CHECK(snapshot.modifiers.ctrl);
            CHECK(snapshot.modifiers.shift);
            CHECK(!snapshot.modifiers.alt);
        }

        TEST_CASE("input snapshot reports movement key releases") {
            RawInputState previous{};
            previous.keyboard.w_down = true;
            previous.keyboard.q_down = true;

            RawInputState current{};
            current.keyboard.a_down = true;

            InputSnapshot const snapshot = buildInputSnapshot(4, previous, current);

            CHECK(!snapshot.keyboard.w.down);
            CHECK(snapshot.keyboard.w.released);
            CHECK(snapshot.keyboard.a.down);
            CHECK(snapshot.keyboard.a.pressed);
            CHECK(!snapshot.keyboard.q.down);
            CHECK(snapshot.keyboard.q.released);
        }

    } // namespace
} // namespace delta::grfx::input
