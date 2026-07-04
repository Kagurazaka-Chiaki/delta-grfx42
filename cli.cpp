#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "console/cmd/application.hpp"
#include "console/cmd/help.hpp"
#include "console/core/kernel.hpp"
#include "console/frontend/argv.hpp"

namespace grfx_console = delta::grfx::console;

namespace {

    void printLines(std::ostream &stream, std::vector<std::string> const &lines) {
        for (std::string const &line: lines) {
            stream << line << '\n';
        }
    }

} // namespace

int main(int argc, char **argv) {
    grfx_console::ConsoleKernel kernel;
    grfx_console::registerHelpCommand(kernel);
    grfx_console::registerClearCommand(kernel);
    grfx_console::registerApplicationCommands(kernel);

    grfx_console::CommandReport const result = grfx_console::runArgv(kernel, argc, argv);
    printLines(std::cout, result.stdout_lines);
    printLines(std::cerr, result.stderr_lines);
    return result.exit_code == 0 ? EXIT_SUCCESS : result.exit_code;
}
