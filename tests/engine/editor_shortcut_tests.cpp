#include "editor/imgui/host/editor_shortcuts.hpp"
#include "input/input_snapshot.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::editor::imgui {
    namespace {

        [[nodiscard]] input::InputSnapshot ctrlShortcutInput() {
            input::InputSnapshot snapshot{};
            snapshot.modifiers.ctrl = true;
            return snapshot;
        }

        TEST_CASE("editor shortcuts map ctrl z to undo") {
            input::InputSnapshot snapshot = ctrlShortcutInput();
            snapshot.keyboard.z.pressed   = true;

            CHECK(editorShortcutAction(snapshot, false) == EditorShortcutAction::Undo);
        }

        TEST_CASE("editor shortcuts map ctrl shift z and ctrl y to redo") {
            input::InputSnapshot shift_z = ctrlShortcutInput();
            shift_z.modifiers.shift      = true;
            shift_z.keyboard.z.pressed   = true;

            input::InputSnapshot ctrl_y = ctrlShortcutInput();
            ctrl_y.keyboard.y.pressed   = true;

            CHECK(editorShortcutAction(shift_z, false) == EditorShortcutAction::Redo);
            CHECK(editorShortcutAction(ctrl_y, false) == EditorShortcutAction::Redo);
        }

        TEST_CASE("editor shortcuts are suppressed by text input and alt") {
            input::InputSnapshot snapshot = ctrlShortcutInput();
            snapshot.keyboard.z.pressed   = true;

            CHECK(editorShortcutAction(snapshot, true) == EditorShortcutAction::None);

            snapshot.modifiers.alt = true;
            CHECK(editorShortcutAction(snapshot, false) == EditorShortcutAction::None);
        }

    } // namespace
} // namespace delta::grfx::editor::imgui
