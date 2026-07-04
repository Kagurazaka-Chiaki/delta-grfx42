#ifndef DELTA_GRFX_EDITOR_IMGUI_PANELS_CONSOLE_PANEL_HPP
#define DELTA_GRFX_EDITOR_IMGUI_PANELS_CONSOLE_PANEL_HPP

#include "command/core/command.hpp"

#include <array>
#include <string>
#include <vector>

#include "console/adapter/editor/session.hpp"
#include "console/core/result.hpp"

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::editor {
    using EditorSelection = command::SelectionState;
    class EditorCommandHost;
} // namespace delta::grfx::editor

namespace delta::grfx::editor::imgui {

    class ConsolePanel {
      public:
        ConsolePanel();

        [[nodiscard]] command::CommandChangeFlags draw(
            scene::World      &world,
            EditorSelection   &selection,
            EditorCommandHost &command_host
        );

      private:
        [[nodiscard]] command::CommandChangeFlags executeInput(
            scene::World      &world,
            EditorSelection   &selection,
            EditorCommandHost &command_host
        );
        void appendReport(console::CommandReport const &report);

        console::EditorConsoleSession session_;
        std::vector<std::string>      output_lines_;
        std::array<char, 256>         input_buffer_{};
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_PANELS_CONSOLE_PANEL_HPP
