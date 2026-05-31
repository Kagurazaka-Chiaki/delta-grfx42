#ifndef DELTA_GRFX_CONSOLE_CMD_HELP_HPP
#define DELTA_GRFX_CONSOLE_CMD_HELP_HPP

#include "console/core/kernel.hpp"

namespace delta::grfx::console {

    void registerHelpCommand(ConsoleKernel &kernel);
    void registerClearCommand(ConsoleKernel &kernel);

} // namespace delta::grfx::console

#endif // DELTA_GRFX_CONSOLE_CMD_HELP_HPP
