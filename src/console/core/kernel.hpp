#ifndef DELTA_GRFX_CONSOLE_CORE_KERNEL_HPP
#define DELTA_GRFX_CONSOLE_CORE_KERNEL_HPP

#include <span>

#include "console/core/invocation.hpp"
#include "console/core/registry.hpp"
#include "console/core/result.hpp"
#include "console/core/spec.hpp"

namespace delta::grfx::console {

    class ConsoleKernel {
      public:
        bool registerCommand(CommandSpec spec, CommandExecutor executor);

        [[nodiscard]] CommandReport                execute(CommandInvocation const &invocation) const;
        [[nodiscard]] std::span<CommandSpec const> commands() const noexcept;

      private:
        [[nodiscard]] CommandReport validateInvocation(
            CommandInvocation const &invocation,
            CommandSpec const       &spec
        ) const;

        CommandRegistry registry_;
    };

} // namespace delta::grfx::console

#endif // DELTA_GRFX_CONSOLE_CORE_KERNEL_HPP
