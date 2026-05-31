#ifndef DELTA_GRFX_COMMAND_DISPATCHER_HPP
#define DELTA_GRFX_COMMAND_DISPATCHER_HPP

#include "command/core/history.hpp"
#include "command/core/registry.hpp"

#include <memory>
#include <string_view>

namespace delta::grfx::command {

    // CommandDispatcher 是命令执行入口，负责把 action/command 接入同一条历史路径。
    // UI、快捷键和未来自动化入口不应绕过它创建并行 mutation 逻辑。
    class CommandDispatcher {
      public:
        [[nodiscard]] bool registerAction(CommandRegistry::ActionDesc desc);

        [[nodiscard]] CommandChangeFlags executeCommand(std::unique_ptr<Command> command, CommandContext &context);
        [[nodiscard]] CommandChangeFlags executeAction(std::string_view action_id, CommandContext &context) const;
        [[nodiscard]] CommandChangeFlags undo(CommandContext &context);
        [[nodiscard]] CommandChangeFlags redo(CommandContext &context);

        [[nodiscard]] bool             canUndo() const noexcept;
        [[nodiscard]] bool             canRedo() const noexcept;
        [[nodiscard]] std::string_view undoName() const noexcept;
        [[nodiscard]] std::string_view redoName() const noexcept;
        [[nodiscard]] std::string_view actionName(std::string_view action_id) const;

        void clear() noexcept;

      private:
        CommandHistory  history_;
        CommandRegistry registry_;
    };

} // namespace delta::grfx::command

#endif // DELTA_GRFX_COMMAND_DISPATCHER_HPP
