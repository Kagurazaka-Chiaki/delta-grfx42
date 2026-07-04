#ifndef DELTA_GRFX_COMMAND_SCENE_EXECUTOR_HPP
#define DELTA_GRFX_COMMAND_SCENE_EXECUTOR_HPP

#include "command/core/command.hpp"
#include "command/core/dispatcher.hpp"
#include "command/core/registry.hpp"

#include <memory>
#include <string_view>

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::command {

    struct SceneCommandOutcome {
        CommandChangeFlags flags = CommandChangeFlags::None;
    };

    // SceneCommandExecutor 是 scene mutation 的共享执行内核。
    // 它不持有 World 生命周期，只集中 command/action/history 语义。
    class SceneCommandExecutor {
      public:
        SceneCommandExecutor();

        [[nodiscard]] bool registerAction(CommandRegistry::ActionDesc desc);

        [[nodiscard]] SceneCommandOutcome executeCommand(
            scene::World            &world,
            SelectionState          &selection,
            std::unique_ptr<Command> command
        );
        [[nodiscard]] SceneCommandOutcome executeAction(
            scene::World    &world,
            SelectionState  &selection,
            std::string_view action_id
        );
        [[nodiscard]] SceneCommandOutcome undo(scene::World &world, SelectionState &selection);
        [[nodiscard]] SceneCommandOutcome redo(scene::World &world, SelectionState &selection);

        [[nodiscard]] bool             canUndo() const noexcept;
        [[nodiscard]] bool             canRedo() const noexcept;
        [[nodiscard]] std::string_view undoName() const noexcept;
        [[nodiscard]] std::string_view redoName() const noexcept;
        [[nodiscard]] std::string_view actionName(std::string_view action_id) const;

        void clear() noexcept;

      private:
        void registerCommonActions();

        CommandDispatcher dispatcher_;
    };

} // namespace delta::grfx::command

#endif // DELTA_GRFX_COMMAND_SCENE_EXECUTOR_HPP
