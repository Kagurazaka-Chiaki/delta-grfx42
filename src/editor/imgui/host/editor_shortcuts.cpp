#include "editor/imgui/host/editor_shortcuts.hpp"

#include "input/input_snapshot.hpp"

namespace delta::grfx::editor::imgui {

    EditorShortcutAction editorShortcutAction(input::InputSnapshot const &input, bool want_text_input) noexcept {
        if (want_text_input || !input.modifiers.ctrl || input.modifiers.alt) {
            return EditorShortcutAction::None;
        }

        if (input.keyboard.z.pressed) {
            return input.modifiers.shift ? EditorShortcutAction::Redo : EditorShortcutAction::Undo;
        }

        if (input.keyboard.y.pressed) {
            return EditorShortcutAction::Redo;
        }

        return EditorShortcutAction::None;
    }

} // namespace delta::grfx::editor::imgui
