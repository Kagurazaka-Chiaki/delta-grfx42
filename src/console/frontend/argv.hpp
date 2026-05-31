#ifndef DELTA_GRFX_CONSOLE_FRONTEND_ARGV_HPP
#define DELTA_GRFX_CONSOLE_FRONTEND_ARGV_HPP

#include "console/core/kernel.hpp"
#include "console/core/result.hpp"

namespace delta::grfx::console {

    [[nodiscard]] CommandResult runArgv(ConsoleKernel const &kernel, int argc, char **argv);

} // namespace delta::grfx::console

#endif // DELTA_GRFX_CONSOLE_FRONTEND_ARGV_HPP
