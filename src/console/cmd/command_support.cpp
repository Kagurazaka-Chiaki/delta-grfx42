#include "console/cmd/command_support.hpp"

#include <utility>

namespace delta::grfx::console {

    CommandReport failureReport(int exit_code, std::string message, std::string category) {
        return {
            .exit_code      = exit_code,
            .stdout_lines   = {},
            .stderr_lines   = {std::move(message)},
            .artifacts      = {},
            .error_category = std::move(category),
        };
    }

    std::string const *optionValue(CommandInvocation const &invocation, std::string const &name) noexcept {
        auto const found = invocation.options.find(name);
        if (found == invocation.options.end()) {
            return nullptr;
        }
        return &found->second;
    }

    bool hasOption(CommandInvocation const &invocation, std::string const &name) noexcept {
        return invocation.options.find(name) != invocation.options.end();
    }

    CommandInvocation sceneCommandBodyInvocation(
        CommandInvocation const                &invocation,
        std::initializer_list<std::string_view> cli_only_options
    ) {
        CommandInvocation body = invocation;
        // CLI 文件级 option 只描述 session/load/save，不属于 future REPL 共用的 scene command body。
        for (std::string_view const option: cli_only_options) {
            body.options.erase(std::string{option});
        }
        return body;
    }

} // namespace delta::grfx::console
