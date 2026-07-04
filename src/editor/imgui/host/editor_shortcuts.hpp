#ifndef DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_SHORTCUTS_HPP
#define DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_SHORTCUTS_HPP

#include "input/input_snapshot.hpp"

namespace delta::grfx::editor::imgui {

    enum class EditorShortcutAction {
        None,
        Undo,
        Redo,
    };

    [[nodiscard]] EditorShortcutAction editorShortcutAction(
        input::InputSnapshot const &input,
        bool                        want_text_input
    ) noexcept;

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_SHORTCUTS_HPP
