#ifndef DELTA_GRFX_CONSOLE_CORE_INVOCATION_HPP
#define DELTA_GRFX_CONSOLE_CORE_INVOCATION_HPP

#include <string>
#include <unordered_map>
#include <vector>

namespace delta::grfx::console {

    enum class CommandSource {
        Unknown,
        Argv,
        Editor,
        Script,
        Ai,
    };

    struct CommandInvocation {
        std::string                                  raw_line;
        std::string                                  command_name;
        std::vector<std::string>                     positional_args;
        std::unordered_map<std::string, std::string> options;
        CommandSource                                source = CommandSource::Unknown;
    };

} // namespace delta::grfx::console

#endif // DELTA_GRFX_CONSOLE_CORE_INVOCATION_HPP
