#ifndef DELTA_GRFX_COMMAND_TRANSACTION_HPP
#define DELTA_GRFX_COMMAND_TRANSACTION_HPP

#include "command/core/command.hpp"

#include <memory>
#include <string>
#include <vector>

namespace delta::grfx::command {

    class CommandTransactionBuilder {
      public:
        explicit CommandTransactionBuilder(std::string name);

        void addCommand(std::unique_ptr<Command> command);

        [[nodiscard]] bool                     empty() const noexcept;
        [[nodiscard]] std::unique_ptr<Command> build();

      private:
        std::string                           name_;
        std::vector<std::unique_ptr<Command>> commands_;
    };

} // namespace delta::grfx::command

#endif // DELTA_GRFX_COMMAND_TRANSACTION_HPP
