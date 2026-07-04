#ifndef DELTA_GRFX_CONSOLE_ADAPTER_EDITOR_SESSION_HPP
#define DELTA_GRFX_CONSOLE_ADAPTER_EDITOR_SESSION_HPP

#include "command/core/command.hpp"
#include "command/text/scene_command_request.hpp"
#include "editor/editor_selection.hpp"

#include <string_view>

#include "console/core/kernel.hpp"
#include "console/core/result.hpp"

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx {
    namespace editor {
        class EditorCommandHost;
    }
} // namespace delta::grfx

namespace delta::grfx::console {

    struct EditorConsoleExecutionReport {
        CommandReport               result;
        command::CommandChangeFlags flags = command::CommandChangeFlags::None;
    };

    class EditorConsoleSession {
      public:
        EditorConsoleSession();

        [[nodiscard]] EditorConsoleExecutionReport execute(
            std::string_view           line,
            scene::World              &world,
            editor::EditorSelection   &selection,
            editor::EditorCommandHost &command_host
        );

      private:
        void registerCommands();

        [[nodiscard]] CommandReport sceneCommand(CommandInvocation const &invocation);
        [[nodiscard]] CommandReport executeRequest(command::text::SceneCommandRequest const &request);
        [[nodiscard]] CommandReport sceneTreeRequest(command::text::SceneTreeRequest const &request);
        [[nodiscard]] CommandReport selectRequest(command::text::SelectRequest const &request);
        [[nodiscard]] CommandReport reparentRequest(command::text::ReparentRequest const &request);
        [[nodiscard]] CommandReport cameraResetRequest(command::text::CameraResetRequest const &request);
        [[nodiscard]] CommandReport undoRequest(command::text::UndoRequest const &request);
        [[nodiscard]] CommandReport redoRequest(command::text::RedoRequest const &request);

        ConsoleKernel               kernel_;
        scene::World               *current_world_        = nullptr;
        editor::EditorSelection    *current_selection_    = nullptr;
        editor::EditorCommandHost  *current_command_host_ = nullptr;
        command::CommandChangeFlags pending_flags_        = command::CommandChangeFlags::None;
    };

} // namespace delta::grfx::console

#endif // DELTA_GRFX_CONSOLE_ADAPTER_EDITOR_SESSION_HPP
