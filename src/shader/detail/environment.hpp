#ifndef DELTA_GRFX_SHADER_DETAIL_ENVIRONMENT_HPP
#define DELTA_GRFX_SHADER_DETAIL_ENVIRONMENT_HPP

#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <stdlib.h>

namespace delta::grfx::shader::detail {

    [[nodiscard]] inline std::filesystem::path environmentPath(char const *name) {
#if defined(_WIN32)
        char       *from_env = nullptr;
        std::size_t length   = 0;
        if (_dupenv_s(&from_env, &length, name) == 0 && from_env != nullptr && length > 1) {
            std::filesystem::path result{from_env};
            std::free(from_env);
            return result;
        }
        std::free(from_env);
#else
        if (char const *from_env = std::getenv(name); from_env != nullptr && from_env[0] != '\0') {
            return std::filesystem::path{from_env};
        }
#endif
        return {};
    }

} // namespace delta::grfx::shader::detail

#endif // DELTA_GRFX_SHADER_DETAIL_ENVIRONMENT_HPP
