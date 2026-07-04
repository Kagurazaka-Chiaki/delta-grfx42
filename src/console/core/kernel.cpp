#include "console/core/kernel.hpp"

#include <algorithm>
#include <string>
#include <utility>

namespace delta::grfx::console {
    namespace {

        [[nodiscard]] CommandReport successReport() {
            return {
                .exit_code      = 0,
                .stdout_lines   = {},
                .stderr_lines   = {},
                .artifacts      = {},
                .error_category = "ok",
            };
        }

    } // namespace

    bool ConsoleKernel::registerCommand(CommandSpec spec, CommandExecutor executor) {
        return registry_.registerCommand(std::move(spec), std::move(executor));
    }

    CommandReport ConsoleKernel::execute(CommandInvocation const &invocation) const {
        RegisteredCommand const *command = registry_.find(invocation.command_name);
        if (command == nullptr) {
            return {
                .exit_code      = 127,
                .stdout_lines   = {},
                .stderr_lines   = {"Unknown command: " + invocation.command_name},
                .artifacts      = {},
                .error_category = "unknown_command",
            };
        }

        CommandReport validation = validateInvocation(invocation, command->spec);
        if (!validation.succeeded()) {
            return validation;
        }

        CommandReport result = command->executor(invocation);
        if (result.error_category.empty()) {
            result.error_category = result.succeeded() ? "ok" : "command_failed";
        }
        return result;
    }

    std::span<CommandSpec const> ConsoleKernel::commands() const noexcept {
        return registry_.commands();
    }

    CommandReport ConsoleKernel::validateInvocation(
        CommandInvocation const &invocation,
        CommandSpec const       &spec
    ) const {
        if (invocation.positional_args.size() < spec.min_positional_args ||
            invocation.positional_args.size() > spec.max_positional_args) {
            return {
                .exit_code      = 2,
                .stdout_lines   = {},
                .stderr_lines   = {"Usage mismatch: " + spec.name},
                .artifacts      = {},
                .error_category = "schema",
            };
        }

        for (auto const &[option_name, option_value]: invocation.options) {
            (void) option_value;
            auto const found = std::ranges::find(spec.allowed_options, option_name);
            if (found == spec.allowed_options.end()) {
                return {
                    .exit_code      = 2,
                    .stdout_lines   = {},
                    .stderr_lines   = {"Unknown option: --" + option_name},
                    .artifacts      = {},
                    .error_category = "schema",
                };
            }
        }

        return successReport();
    }

} // namespace delta::grfx::console
