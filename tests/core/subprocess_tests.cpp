#include "core/subprocess.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <ios>
#include <string>

namespace delta::grfx::core {
    namespace {

        TEST_CASE("subprocess rejects empty argv") {
            SubprocessRunResult const result = runSubprocess({});

            CHECK_FALSE(ok(result));
            if (!ok(result)) {
                CHECK(result.error().code == ErrorCode::InvalidArgument);
                CHECK(!result.error().message.empty());
            }
        }

        TEST_CASE("subprocess runs argv command and captures stdout") {
            SubprocessRunResult const result = runSubprocess(
                {
                    .args              = {DELTA_GRFX_CMAKE_COMMAND, "-E", "echo", "delta-subprocess"},
                    .working_directory = {},
                    .capture_stdout    = true,
                    .capture_stderr    = true,
            }
            );

            CHECK(ok(result));
            if (!ok(result)) {
                return;
            }
            CHECK(result->exit_code == 0);
            CHECK(result->stdout_text.find("delta-subprocess") != std::string::npos);
        }

        TEST_CASE("subprocess returns output payload for non-zero exit codes") {
            SubprocessRunResult const result = runSubprocess(
                {
                    .args              = {DELTA_GRFX_CMAKE_COMMAND, "-E", "false"},
                    .working_directory = {},
                    .capture_stdout    = true,
                    .capture_stderr    = true,
            }
            );

            CHECK(ok(result));
            if (!ok(result)) {
                return;
            }
            CHECK(result->exit_code != 0);
        }

        TEST_CASE("subprocess reports invalid working directories") {
            std::filesystem::path const missing_directory =
                std::filesystem::temp_directory_path() / "delta_grfx_missing_subprocess_directory";
            std::filesystem::remove_all(missing_directory);

            SubprocessRunResult const missing_result = runSubprocess(
                {
                    .args              = {DELTA_GRFX_CMAKE_COMMAND, "-E", "echo", "unused"},
                    .working_directory = missing_directory,
                    .capture_stdout    = true,
                    .capture_stderr    = true,
            }
            );

            CHECK_FALSE(ok(missing_result));
            if (!ok(missing_result)) {
                CHECK(missing_result.error().code == ErrorCode::FileNotFound);
                CHECK(!missing_result.error().message.empty());
            }

            std::filesystem::path const file_path =
                std::filesystem::temp_directory_path() / "delta_grfx_subprocess_working_directory_file";
            {
                std::ofstream output{file_path, std::ios::out | std::ios::binary};
                output << "not a directory";
            }

            SubprocessRunResult const file_result = runSubprocess(
                {
                    .args              = {DELTA_GRFX_CMAKE_COMMAND, "-E", "echo", "unused"},
                    .working_directory = file_path,
                    .capture_stdout    = true,
                    .capture_stderr    = true,
            }
            );

            CHECK_FALSE(ok(file_result));
            if (!ok(file_result)) {
                CHECK(file_result.error().code == ErrorCode::InvalidArgument);
                CHECK(!file_result.error().message.empty());
            }

            std::filesystem::remove(file_path);
        }

    } // namespace
} // namespace delta::grfx::core
