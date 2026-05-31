#include "command/core/command.hpp"

#include "command/core/context.hpp"

namespace delta::grfx::command {

    scene::ValidationStatus Command::validate(CommandContext const &) const {
        return core::success<scene::ValidationErrorCode>();
    }

    bool Command::isNoop(CommandContext const &) const noexcept {
        return false;
    }

    CommandChangeFlags Command::redo(CommandContext &context) {
        return execute(context);
    }

} // namespace delta::grfx::command
