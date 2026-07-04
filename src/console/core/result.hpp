#ifndef DELTA_GRFX_CONSOLE_CORE_RESULT_HPP
#define DELTA_GRFX_CONSOLE_CORE_RESULT_HPP

#include <string>
#include <unordered_map>
#include <vector>

namespace delta::grfx::console {

    struct CommandReport {
        int                                          exit_code = 0;
        std::vector<std::string>                     stdout_lines;
        std::vector<std::string>                     stderr_lines;
        std::unordered_map<std::string, std::string> artifacts;
        std::string                                  error_category;

        [[nodiscard]] bool succeeded() const noexcept {
            return exit_code == 0;
        }
    };

} // namespace delta::grfx::console

#endif // DELTA_GRFX_CONSOLE_CORE_RESULT_HPP
