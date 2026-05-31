#include "command/compose/transaction.hpp"

#include "command/compose/composite.hpp"
#include "command/core/command.hpp"

#include <memory>
#include <string>
#include <utility>

namespace delta::grfx::command {

    CommandTransactionBuilder::CommandTransactionBuilder(std::string name)
        : name_(std::move(name)) {
    }

    void CommandTransactionBuilder::addCommand(std::unique_ptr<Command> command) {
        if (command != nullptr) {
            commands_.push_back(std::move(command));
        }
    }

    bool CommandTransactionBuilder::empty() const noexcept {
        return commands_.empty();
    }

    std::unique_ptr<Command> CommandTransactionBuilder::build() {
        if (commands_.empty()) {
            return nullptr;
        }

        auto composite = std::make_unique<CompositeCommand>(std::move(name_));
        for (std::unique_ptr<Command> &command: commands_) {
            composite->addCommand(std::move(command));
        }
        commands_.clear();
        return composite;
    }

} // namespace delta::grfx::command
