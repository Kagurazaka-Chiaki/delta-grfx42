#include "command/core/history.hpp"

#include "command/core/command.hpp"
#include "command/core/context.hpp"

#include <memory>
#include <string_view>
#include <utility>

namespace delta::grfx::command {

    bool CommandHistory::canUndo() const noexcept {
        return !undo_stack_.empty();
    }

    bool CommandHistory::canRedo() const noexcept {
        return !redo_stack_.empty();
    }

    std::string_view CommandHistory::undoName() const noexcept {
        if (!canUndo()) {
            return {};
        }

        return undo_stack_.back()->name();
    }

    std::string_view CommandHistory::redoName() const noexcept {
        if (!canRedo()) {
            return {};
        }

        return redo_stack_.back()->name();
    }

    CommandChangeFlags CommandHistory::execute(std::unique_ptr<Command> command, CommandContext &context) {
        if (command == nullptr) {
            return CommandChangeFlags::None;
        }

        scene::ValidationStatus const validation = command->validate(context);
        if (!core::ok(validation) || command->isNoop(context)) {
            return CommandChangeFlags::None;
        }

        CommandChangeFlags const flags = command->execute(context);
        if (!hasAny(flags)) {
            return CommandChangeFlags::None;
        }

        redo_stack_.clear();
        undo_stack_.push_back(std::move(command));
        return flags;
    }

    CommandChangeFlags CommandHistory::undo(CommandContext &context) {
        if (!canUndo()) {
            return CommandChangeFlags::None;
        }

        std::unique_ptr<Command> command = std::move(undo_stack_.back());
        undo_stack_.pop_back();

        CommandChangeFlags const flags = command->undo(context);
        redo_stack_.push_back(std::move(command));
        return flags;
    }

    CommandChangeFlags CommandHistory::redo(CommandContext &context) {
        if (!canRedo()) {
            return CommandChangeFlags::None;
        }

        std::unique_ptr<Command> command = std::move(redo_stack_.back());
        redo_stack_.pop_back();

        CommandChangeFlags const flags = command->redo(context);
        undo_stack_.push_back(std::move(command));
        return flags;
    }

    void CommandHistory::clear() noexcept {
        undo_stack_.clear();
        redo_stack_.clear();
    }

} // namespace delta::grfx::command
