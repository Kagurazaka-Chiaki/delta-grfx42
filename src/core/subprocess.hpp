#ifndef DELTA_GRFX_CORE_SUBPROCESS_HPP
#define DELTA_GRFX_CORE_SUBPROCESS_HPP

#include "core/result.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace delta::grfx::core {

    struct SubprocessRunDesc {
        std::vector<std::string> args;
        std::filesystem::path    working_directory;
        bool                     capture_stdout = true;
        bool                     capture_stderr = true;
    };

    struct SubprocessRun {
        int         exit_code = -1;
        std::string stdout_text;
        std::string stderr_text;
    };

    using SubprocessRunResult = Result<SubprocessRun>;

    [[nodiscard]] SubprocessRunResult runSubprocess(SubprocessRunDesc const &desc);

} // namespace delta::grfx::core

#endif // DELTA_GRFX_CORE_SUBPROCESS_HPP
