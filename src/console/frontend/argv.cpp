#include "console/frontend/argv.hpp"

#include "core/result.hpp"

#include <string_view>
#include <vector>

#include "console/core/parser.hpp"

namespace delta::grfx::console {

    CommandResult runArgv(ConsoleKernel const &kernel, int argc, char **argv) {
        std::vector<std::string_view> tokens;
        if (argc <= 1) {
            tokens.push_back("editor");
        } else {
            tokens.reserve(static_cast<std::size_t>(argc - 1));
            for (int index = 1; index < argc; ++index) {
                tokens.push_back(argv[index]);
            }
        }

        if (!tokens.empty() && !tokens.front().empty() && tokens.front().front() == '-') {
            return {
                .exit_code      = 2,
                .stdout_lines   = {},
                .stderr_lines   = {"Expected console command name before options."},
                .artifacts      = {},
                .error_category = "parse",
            };
        }

        ConsoleParser const                   parser;
        core::Result<CommandInvocation> const invocation = parser.parseTokens(tokens, CommandSource::Argv);
        if (!core::ok(invocation)) {
            return {
                .exit_code      = 2,
                .stdout_lines   = {},
                .stderr_lines   = {invocation.error().message},
                .artifacts      = {},
                .error_category = "parse",
            };
        }

        return kernel.execute(*invocation);
    }

} // namespace delta::grfx::console
