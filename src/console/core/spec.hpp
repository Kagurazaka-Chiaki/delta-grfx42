#ifndef DELTA_GRFX_CONSOLE_CORE_SPEC_HPP
#define DELTA_GRFX_CONSOLE_CORE_SPEC_HPP

#include <cstddef>
#include <limits>
#include <string>
#include <vector>

namespace delta::grfx::console {

    struct CommandSpec {
        std::string              name;
        std::vector<std::string> aliases;
        std::string              help;
        // allowed_options 是严格白名单；空列表表示该命令不接受任何 option。
        std::vector<std::string> allowed_options;
        std::size_t              min_positional_args = 0;
        std::size_t              max_positional_args = std::numeric_limits<std::size_t>::max();
    };

} // namespace delta::grfx::console

#endif // DELTA_GRFX_CONSOLE_CORE_SPEC_HPP
