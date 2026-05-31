#include "command/compose/composite.hpp"

#include "command/core/command.hpp"
#include "command/core/context.hpp"
#include "scene/validation.hpp"

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace delta::grfx::command {

    CompositeCommand::CompositeCommand(std::string name)
        : name_(std::move(name)) {
    }

    void CompositeCommand::addCommand(std::unique_ptr<Command> command) {
        if (command != nullptr) {
            commands_.push_back(std::move(command));
        }
    }

    bool CompositeCommand::empty() const noexcept {
        return commands_.empty();
    }

    std::string_view CompositeCommand::name() const noexcept {
        return name_;
    }

    scene::ValidationStatus CompositeCommand::validate(CommandContext const &context) const {
        for (std::unique_ptr<Command> const &command: commands_) {
            if (command == nullptr) {
                continue;
            }

            scene::ValidationStatus const validation = command->validate(context);
            if (!core::ok(validation)) {
                return validation;
            }
        }

        return core::success<scene::ValidationErrorCode>();
    }

    bool CompositeCommand::isNoop(CommandContext const &context) const noexcept {
        for (std::unique_ptr<Command> const &command: commands_) {
            if (command != nullptr && !command->isNoop(context)) {
                return false;
            }
        }

        return true;
    }

    CommandChangeFlags CompositeCommand::execute(CommandContext &context) {
        executed_.clear();
        executed_.reserve(commands_.size());

        CommandChangeFlags flags = CommandChangeFlags::None;
        for (std::unique_ptr<Command> &command: commands_) {
            if (command == nullptr || command->isNoop(context)) {
                executed_.push_back(false);
                continue;
            }

            CommandChangeFlags const command_flags = command->execute(context);
            bool const               executed      = hasAny(command_flags);
            executed_.push_back(executed);
            flags |= command_flags;
        }

        return flags;
    }

    CommandChangeFlags CompositeCommand::undo(CommandContext &context) {
        CommandChangeFlags flags = CommandChangeFlags::None;
        for (std::size_t command_index = commands_.size(); command_index > 0; --command_index) {
            std::size_t const index = command_index - 1;
            if (index >= executed_.size() || !executed_[index] || commands_[index] == nullptr) {
                continue;
            }

            flags |= commands_[index]->undo(context);
        }

        return flags;
    }

    CommandChangeFlags CompositeCommand::redo(CommandContext &context) {
        // 子命令自身负责 redo 语义；Composite 只重新驱动这一组已记录命令。
        return execute(context);
    }

} // namespace delta::grfx::command
