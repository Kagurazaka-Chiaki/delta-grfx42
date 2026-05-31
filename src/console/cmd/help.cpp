#include "console/cmd/help.hpp"

#include <string>
#include <utility>

#include "console/core/invocation.hpp"
#include "console/core/kernel.hpp"
#include "console/core/result.hpp"
#include "console/core/spec.hpp"

namespace delta::grfx::console {

    void registerHelpCommand(ConsoleKernel &kernel) {
        kernel.registerCommand(
            CommandSpec{
                .name                = "help",
                .aliases             = {"?"},
                .help                = "List registered console commands.",
                .allowed_options     = {},
                .min_positional_args = 0,
                .max_positional_args = 0,
            },
            [&kernel](CommandInvocation const &) {
                CommandResult result;
                result.stdout_lines.push_back("Commands:");
                for (CommandSpec const &spec: kernel.commands()) {
                    std::string line = "  " + spec.name;
                    if (!spec.aliases.empty()) {
                        line += " (";
                        for (std::size_t index = 0; index < spec.aliases.size(); ++index) {
                            if (index > 0) {
                                line += ", ";
                            }
                            line += spec.aliases[index];
                        }
                        line += ")";
                    }
                    if (!spec.help.empty()) {
                        line += " - " + spec.help;
                    }
                    result.stdout_lines.push_back(std::move(line));
                }
                result.error_category = "ok";
                return result;
            }
        );
    }

    void registerClearCommand(ConsoleKernel &kernel) {
        kernel.registerCommand(
            CommandSpec{
                .name                = "clear",
                .aliases             = {"cls"},
                .help                = "Clear the console output.",
                .allowed_options     = {},
                .min_positional_args = 0,
                .max_positional_args = 0,
            },
            [](CommandInvocation const &) {
                CommandResult result;
                result.artifacts["console.clear"] = "true";
                result.error_category             = "ok";
                return result;
            }
        );
    }

} // namespace delta::grfx::console
