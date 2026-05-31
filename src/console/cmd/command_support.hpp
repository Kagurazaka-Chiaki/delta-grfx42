#ifndef DELTA_GRFX_CONSOLE_CMD_COMMAND_SUPPORT_HPP
#define DELTA_GRFX_CONSOLE_CMD_COMMAND_SUPPORT_HPP

#include <initializer_list>
#include <string>
#include <string_view>

#include "console/core/invocation.hpp"
#include "console/core/result.hpp"

namespace delta::grfx::console {

    [[nodiscard]] CommandResult failureResult(int exit_code, std::string message, std::string category);

    [[nodiscard]] std::string const *optionValue(
        CommandInvocation const &invocation,
        std::string const       &name
    ) noexcept;

    [[nodiscard]] bool hasOption(CommandInvocation const &invocation, std::string const &name) noexcept;

    [[nodiscard]] CommandInvocation sceneCommandBodyInvocation(
        CommandInvocation const                &invocation,
        std::initializer_list<std::string_view> cli_only_options
    );

} // namespace delta::grfx::console

#endif // DELTA_GRFX_CONSOLE_CMD_COMMAND_SUPPORT_HPP
