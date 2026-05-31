#ifndef DELTA_GRFX_EDITOR_CONSOLE_SESSION_HPP
#define DELTA_GRFX_EDITOR_CONSOLE_SESSION_HPP

#include "command/core/command.hpp"
#include "command/text/scene_command_request.hpp"
#include "editor/editor_selection.hpp"

#include <string_view>

#include "console/core/kernel.hpp"
#include "console/core/result.hpp"

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::editor {

    class EditorCommandHost;

    struct EditorConsoleExecutionResult {
        console::CommandResult      result;
        command::CommandChangeFlags flags = command::CommandChangeFlags::None;
    };

    class EditorConsoleSession {
      public:
        EditorConsoleSession();

        [[nodiscard]] EditorConsoleExecutionResult execute(
            std::string_view   line,
            scene::World      &world,
            EditorSelection   &selection,
            EditorCommandHost &command_host
        );

      private:
        void registerCommands();

        [[nodiscard]] console::CommandResult sceneCommand(console::CommandInvocation const &invocation);
        [[nodiscard]] console::CommandResult executeRequest(command::text::SceneCommandRequest const &request);
        [[nodiscard]] console::CommandResult sceneTreeRequest(command::text::SceneTreeRequest const &request);
        [[nodiscard]] console::CommandResult selectRequest(command::text::SelectRequest const &request);
        [[nodiscard]] console::CommandResult reparentRequest(command::text::ReparentRequest const &request);
        [[nodiscard]] console::CommandResult undoRequest(command::text::UndoRequest const &request);
        [[nodiscard]] console::CommandResult redoRequest(command::text::RedoRequest const &request);

        console::ConsoleKernel      kernel_;
        scene::World               *current_world_        = nullptr;
        EditorSelection            *current_selection_    = nullptr;
        EditorCommandHost          *current_command_host_ = nullptr;
        command::CommandChangeFlags pending_flags_        = command::CommandChangeFlags::None;
    };

} // namespace delta::grfx::editor

#endif // DELTA_GRFX_EDITOR_CONSOLE_SESSION_HPP
