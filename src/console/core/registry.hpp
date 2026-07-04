#ifndef DELTA_GRFX_CONSOLE_CORE_REGISTRY_HPP
#define DELTA_GRFX_CONSOLE_CORE_REGISTRY_HPP

#include <functional>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

#include "console/core/invocation.hpp"
#include "console/core/result.hpp"
#include "console/core/spec.hpp"

namespace delta::grfx::console {

    using CommandExecutor = std::function<CommandReport(CommandInvocation const &)>;

    struct RegisteredCommand {
        CommandSpec     spec;
        CommandExecutor executor;
    };

    class CommandRegistry {
      public:
        bool registerCommand(CommandSpec spec, CommandExecutor executor);

        [[nodiscard]] RegisteredCommand const     *find(std::string const &name) const noexcept;
        [[nodiscard]] std::span<CommandSpec const> commands() const noexcept;

      private:
        std::vector<CommandSpec>                     specs_;
        std::vector<RegisteredCommand>               commands_;
        std::unordered_map<std::string, std::size_t> name_to_index_;
    };

} // namespace delta::grfx::console

#endif // DELTA_GRFX_CONSOLE_CORE_REGISTRY_HPP
