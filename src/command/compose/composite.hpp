#ifndef DELTA_GRFX_COMMAND_COMPOSITE_HPP
#define DELTA_GRFX_COMMAND_COMPOSITE_HPP

#include "command/core/command.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace delta::grfx::command {

    class CompositeCommand : public Command {
      public:
        explicit CompositeCommand(std::string name);

        void addCommand(std::unique_ptr<Command> command);

        [[nodiscard]] bool                    empty() const noexcept;
        [[nodiscard]] std::string_view        name() const noexcept override;
        [[nodiscard]] scene::ValidationStatus validate(CommandContext const &context) const override;
        [[nodiscard]] bool                    isNoop(CommandContext const &context) const noexcept override;

        CommandChangeFlags execute(CommandContext &context) override;
        CommandChangeFlags undo(CommandContext &context) override;
        CommandChangeFlags redo(CommandContext &context) override;

      private:
        std::string                           name_;
        std::vector<std::unique_ptr<Command>> commands_;
        std::vector<bool>                     executed_;
    };

} // namespace delta::grfx::command

#endif // DELTA_GRFX_COMMAND_COMPOSITE_HPP
