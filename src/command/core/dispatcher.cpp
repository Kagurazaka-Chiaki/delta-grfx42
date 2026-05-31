#include "command/core/dispatcher.hpp"

#include "command/core/command.hpp"
#include "command/core/context.hpp"
#include "command/core/registry.hpp"

#include <memory>
#include <string_view>
#include <utility>

namespace delta::grfx::command {

    bool CommandDispatcher::registerAction(CommandRegistry::ActionDesc desc) {
        return registry_.registerAction(std::move(desc));
    }

    CommandChangeFlags CommandDispatcher::executeCommand(
        std::unique_ptr<Command> command,
        CommandContext          &context
    ) {
        return history_.execute(std::move(command), context);
    }

    CommandChangeFlags CommandDispatcher::executeAction(std::string_view action_id, CommandContext &context) const {
        return registry_.execute(action_id, context);
    }

    CommandChangeFlags CommandDispatcher::undo(CommandContext &context) {
        return history_.undo(context);
    }

    CommandChangeFlags CommandDispatcher::redo(CommandContext &context) {
        return history_.redo(context);
    }

    bool CommandDispatcher::canUndo() const noexcept {
        return history_.canUndo();
    }

    bool CommandDispatcher::canRedo() const noexcept {
        return history_.canRedo();
    }

    std::string_view CommandDispatcher::undoName() const noexcept {
        return history_.undoName();
    }

    std::string_view CommandDispatcher::redoName() const noexcept {
        return history_.redoName();
    }

    std::string_view CommandDispatcher::actionName(std::string_view action_id) const {
        return registry_.actionName(action_id);
    }

    void CommandDispatcher::clear() noexcept {
        history_.clear();
    }

} // namespace delta::grfx::command
