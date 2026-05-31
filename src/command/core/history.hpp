#ifndef DELTA_GRFX_COMMAND_HISTORY_HPP
#define DELTA_GRFX_COMMAND_HISTORY_HPP

#include "command/core/command.hpp"

#include <memory>
#include <string_view>
#include <vector>

namespace delta::grfx::command {

    // CommandHistory 是 undo/redo 的运行时审计边界，保存已应用命令的可逆历史。
    // 它只管理命令顺序和回放，不解释具体 UI 或输入来源。
    class CommandHistory {
      public:
        [[nodiscard]] bool canUndo() const noexcept;
        [[nodiscard]] bool canRedo() const noexcept;

        [[nodiscard]] std::string_view undoName() const noexcept;
        [[nodiscard]] std::string_view redoName() const noexcept;

        [[nodiscard]] CommandChangeFlags execute(std::unique_ptr<Command> command, CommandContext &context);
        [[nodiscard]] CommandChangeFlags undo(CommandContext &context);
        [[nodiscard]] CommandChangeFlags redo(CommandContext &context);

        void clear() noexcept;

      private:
        std::vector<std::unique_ptr<Command>> undo_stack_;
        std::vector<std::unique_ptr<Command>> redo_stack_;
    };

} // namespace delta::grfx::command

#endif // DELTA_GRFX_COMMAND_HISTORY_HPP
