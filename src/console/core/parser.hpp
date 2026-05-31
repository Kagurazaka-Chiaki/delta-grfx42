#ifndef DELTA_GRFX_CONSOLE_CORE_PARSER_HPP
#define DELTA_GRFX_CONSOLE_CORE_PARSER_HPP

#include "core/result.hpp"

#include <span>
#include <string>
#include <string_view>

#include "console/core/invocation.hpp"

namespace delta::grfx::console {

    class ConsoleParser {
      public:
        [[nodiscard]] core::Result<CommandInvocation> parseLine(
            std::string_view line,
            CommandSource    source = CommandSource::Editor
        ) const;

        [[nodiscard]] core::Result<CommandInvocation> parseTokens(
            std::span<std::string_view const> tokens,
            CommandSource                     source = CommandSource::Argv
        ) const;

      private:
        [[nodiscard]] static core::Result<std::vector<std::string>> tokenize(std::string_view line);
    };

} // namespace delta::grfx::console

#endif // DELTA_GRFX_CONSOLE_CORE_PARSER_HPP
