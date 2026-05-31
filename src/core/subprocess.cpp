#include "core/subprocess.hpp"

#include <array>
#include <cstddef>
#include <filesystem>
#include <string>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#if defined(_WIN32)
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h> // IWYU pragma: keep
#else
    #include <cerrno>
    #include <cstring>
    #include <sys/wait.h>
    #include <unistd.h>
#endif

namespace delta::grfx::core {
    namespace {

        [[nodiscard]] Status validateWorkingDirectory(std::filesystem::path const &working_directory) {
            if (working_directory.empty()) {
                return {};
            }

            std::error_code error_code;
            bool const      exists = std::filesystem::exists(working_directory, error_code);
            if (error_code) {
                return fail(ErrorCode::IoError, error_code.message());
            }
            if (!exists) {
                return fail(ErrorCode::FileNotFound, "Subprocess working directory does not exist.");
            }

            bool const is_directory = std::filesystem::is_directory(working_directory, error_code);
            if (error_code) {
                return fail(ErrorCode::IoError, error_code.message());
            }
            if (!is_directory) {
                return fail(ErrorCode::InvalidArgument, "Subprocess working directory is not a directory.");
            }

            return {};
        }

#if defined(_WIN32)
        [[nodiscard]] std::wstring utf8ToWide(std::string const &text) {
            if (text.empty()) {
                return {};
            }

            int const size = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
            if (size <= 0) {
                return {};
            }

            std::wstring wide(static_cast<std::size_t>(size), L'\0');
            MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), size);
            return wide;
        }

        [[nodiscard]] std::string windowsErrorMessage(DWORD error_code) {
            LPWSTR      message = nullptr;
            DWORD const size    = FormatMessageW(
                FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                nullptr,
                error_code,
                MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                reinterpret_cast<LPWSTR>(&message),
                0,
                nullptr
            );
            if (size == 0 || message == nullptr) {
                return "Windows error " + std::to_string(error_code);
            }

            int const   utf8_size = WideCharToMultiByte(CP_UTF8, 0, message, static_cast<int>(size), nullptr, 0, nullptr, nullptr);
            std::string result(static_cast<std::size_t>(utf8_size), '\0');
            WideCharToMultiByte(CP_UTF8, 0, message, static_cast<int>(size), result.data(), utf8_size, nullptr, nullptr);
            LocalFree(message);
            return result;
        }

        [[nodiscard]] std::wstring quoteWindowsArgument(std::string const &argument) {
            bool const         needs_quotes = argument.empty() || argument.find_first_of(" \t\n\v\"") != std::string::npos;
            std::wstring const wide         = utf8ToWide(argument);
            if (!needs_quotes) {
                return wide;
            }

            std::wstring quoted;
            quoted.reserve(wide.size() + 2);
            quoted.push_back(L'"');
            std::size_t backslash_count = 0;
            for (wchar_t const character: wide) {
                if (character == L'\\') {
                    ++backslash_count;
                    continue;
                }
                if (character == L'"') {
                    quoted.append(backslash_count * 2 + 1, L'\\');
                    quoted.push_back(character);
                    backslash_count = 0;
                    continue;
                }
                quoted.append(backslash_count, L'\\');
                backslash_count = 0;
                quoted.push_back(character);
            }
            quoted.append(backslash_count * 2, L'\\');
            quoted.push_back(L'"');
            return quoted;
        }

        [[nodiscard]] std::wstring commandLineFromArgs(std::vector<std::string> const &args) {
            std::wstring command_line;
            for (std::string const &arg: args) {
                if (!command_line.empty()) {
                    command_line.push_back(L' ');
                }
                command_line += quoteWindowsArgument(arg);
            }
            return command_line;
        }

        [[nodiscard]] std::string readHandleToString(HANDLE handle) {
            std::string            output;
            std::array<char, 4096> buffer{};
            DWORD                  bytes_read = 0;
            while (ReadFile(handle, buffer.data(), static_cast<DWORD>(buffer.size()), &bytes_read, nullptr) &&
                   bytes_read > 0) {
                output.append(buffer.data(), bytes_read);
            }
            return output;
        }

        struct WindowsPipe {
            HANDLE read  = nullptr;
            HANDLE write = nullptr;
        };

        [[nodiscard]] bool createPipe(WindowsPipe &pipe) {
            SECURITY_ATTRIBUTES security_attributes{
                .nLength              = sizeof(SECURITY_ATTRIBUTES),
                .lpSecurityDescriptor = nullptr,
                .bInheritHandle       = TRUE,
            };
            if (!CreatePipe(&pipe.read, &pipe.write, &security_attributes, 0)) {
                return false;
            }
            if (!SetHandleInformation(pipe.read, HANDLE_FLAG_INHERIT, 0)) {
                CloseHandle(pipe.read);
                CloseHandle(pipe.write);
                pipe.read  = nullptr;
                pipe.write = nullptr;
                return false;
            }
            return true;
        }

        void closeHandle(HANDLE &handle) {
            if (handle != nullptr) {
                CloseHandle(handle);
                handle = nullptr;
            }
        }
#else
        [[nodiscard]] std::string readFdToString(int fd) {
            std::string            output;
            std::array<char, 4096> buffer{};
            while (true) {
                ssize_t const bytes_read = read(fd, buffer.data(), buffer.size());
                if (bytes_read > 0) {
                    output.append(buffer.data(), static_cast<std::size_t>(bytes_read));
                    continue;
                }
                if (bytes_read < 0 && errno == EINTR) {
                    continue;
                }
                break;
            }
            return output;
        }

        void closeFd(int &fd) {
            if (fd >= 0) {
                close(fd);
                fd = -1;
            }
        }
#endif

    } // namespace

    SubprocessRunResult runSubprocess(SubprocessRunDesc const &desc) {
        if (desc.args.empty() || desc.args.front().empty()) {
            return fail(ErrorCode::InvalidArgument, "Subprocess args must include an executable.");
        }

        Status const working_directory_status = validateWorkingDirectory(desc.working_directory);
        if (!ok(working_directory_status)) {
            return fail(working_directory_status.error());
        }

#if defined(_WIN32)
        WindowsPipe stdout_pipe{};
        WindowsPipe stderr_pipe{};
        if (desc.capture_stdout && !createPipe(stdout_pipe)) {
            return fail(ErrorCode::IoError, windowsErrorMessage(GetLastError()));
        }
        if (desc.capture_stderr && !createPipe(stderr_pipe)) {
            closeHandle(stdout_pipe.read);
            closeHandle(stdout_pipe.write);
            return fail(ErrorCode::IoError, windowsErrorMessage(GetLastError()));
        }

        STARTUPINFOW startup_info{};
        startup_info.cb = sizeof(startup_info);
        if (desc.capture_stdout || desc.capture_stderr) {
            startup_info.dwFlags |= STARTF_USESTDHANDLES;
            startup_info.hStdInput  = GetStdHandle(STD_INPUT_HANDLE);
            startup_info.hStdOutput = desc.capture_stdout ? stdout_pipe.write : GetStdHandle(STD_OUTPUT_HANDLE);
            startup_info.hStdError  = desc.capture_stderr ? stderr_pipe.write : GetStdHandle(STD_ERROR_HANDLE);
        }

        PROCESS_INFORMATION process_info{};
        std::wstring        command_line          = commandLineFromArgs(desc.args);
        std::wstring        working_directory     = desc.working_directory.empty() ? std::wstring{} : desc.working_directory.wstring();
        wchar_t            *working_directory_ptr = working_directory.empty() ? nullptr : working_directory.data();
        BOOL const          created               = CreateProcessW(
            nullptr,
            command_line.data(),
            nullptr,
            nullptr,
            TRUE,
            0,
            nullptr,
            working_directory_ptr,
            &startup_info,
            &process_info
        );

        closeHandle(stdout_pipe.write);
        closeHandle(stderr_pipe.write);

        if (!created) {
            DWORD const error_code = GetLastError();
            closeHandle(stdout_pipe.read);
            closeHandle(stderr_pipe.read);
            return fail(ErrorCode::IoError, windowsErrorMessage(error_code));
        }

        std::string stdout_text;
        std::string stderr_text;
        std::thread stdout_reader;
        std::thread stderr_reader;
        if (desc.capture_stdout) {
            stdout_reader = std::thread{[&stdout_text, handle = stdout_pipe.read] {
                stdout_text = readHandleToString(handle);
            }};
        }
        if (desc.capture_stderr) {
            stderr_reader = std::thread{[&stderr_text, handle = stderr_pipe.read] {
                stderr_text = readHandleToString(handle);
            }};
        }

        WaitForSingleObject(process_info.hProcess, INFINITE);
        if (stdout_reader.joinable()) {
            stdout_reader.join();
        }
        if (stderr_reader.joinable()) {
            stderr_reader.join();
        }
        closeHandle(stdout_pipe.read);
        closeHandle(stderr_pipe.read);

        DWORD exit_code = 0;
        if (!GetExitCodeProcess(process_info.hProcess, &exit_code)) {
            DWORD const error_code = GetLastError();
            CloseHandle(process_info.hThread);
            CloseHandle(process_info.hProcess);
            return fail(ErrorCode::IoError, windowsErrorMessage(error_code));
        }
        CloseHandle(process_info.hThread);
        CloseHandle(process_info.hProcess);

        return SubprocessRun{
            .exit_code   = static_cast<int>(exit_code),
            .stdout_text = std::move(stdout_text),
            .stderr_text = std::move(stderr_text),
        };
#else
        int stdout_pipe[2] = {-1, -1};
        int stderr_pipe[2] = {-1, -1};
        if (desc.capture_stdout && pipe(stdout_pipe) != 0) {
            return fail(ErrorCode::IoError, std::strerror(errno));
        }
        if (desc.capture_stderr && pipe(stderr_pipe) != 0) {
            closeFd(stdout_pipe[0]);
            closeFd(stdout_pipe[1]);
            return fail(ErrorCode::IoError, std::strerror(errno));
        }

        pid_t const pid = fork();
        if (pid < 0) {
            closeFd(stdout_pipe[0]);
            closeFd(stdout_pipe[1]);
            closeFd(stderr_pipe[0]);
            closeFd(stderr_pipe[1]);
            return fail(ErrorCode::IoError, std::strerror(errno));
        }

        if (pid == 0) {
            if (!desc.working_directory.empty()) {
                if (chdir(desc.working_directory.c_str()) != 0) {
                    _exit(127);
                }
            }
            if (desc.capture_stdout) {
                dup2(stdout_pipe[1], STDOUT_FILENO);
            }
            if (desc.capture_stderr) {
                dup2(stderr_pipe[1], STDERR_FILENO);
            }
            closeFd(stdout_pipe[0]);
            closeFd(stdout_pipe[1]);
            closeFd(stderr_pipe[0]);
            closeFd(stderr_pipe[1]);

            std::vector<char *> argv;
            argv.reserve(desc.args.size() + 1);
            for (std::string const &arg: desc.args) {
                argv.push_back(const_cast<char *>(arg.c_str()));
            }
            argv.push_back(nullptr);
            execvp(argv.front(), argv.data());
            _exit(127);
        }

        closeFd(stdout_pipe[1]);
        closeFd(stderr_pipe[1]);

        std::string stdout_text;
        std::string stderr_text;
        std::thread stdout_reader;
        std::thread stderr_reader;
        if (desc.capture_stdout) {
            stdout_reader = std::thread{[&stdout_text, fd = stdout_pipe[0]] {
                stdout_text = readFdToString(fd);
            }};
        }
        if (desc.capture_stderr) {
            stderr_reader = std::thread{[&stderr_text, fd = stderr_pipe[0]] {
                stderr_text = readFdToString(fd);
            }};
        }

        int status = 0;
        while (true) {
            pid_t const wait_result = waitpid(pid, &status, 0);
            if (wait_result >= 0) {
                break;
            }
            if (errno == EINTR) {
                continue;
            }
            int const wait_error = errno;
            if (stdout_reader.joinable()) {
                stdout_reader.join();
            }
            if (stderr_reader.joinable()) {
                stderr_reader.join();
            }
            closeFd(stdout_pipe[0]);
            closeFd(stderr_pipe[0]);
            return fail(ErrorCode::IoError, std::strerror(wait_error));
        }
        if (stdout_reader.joinable()) {
            stdout_reader.join();
        }
        if (stderr_reader.joinable()) {
            stderr_reader.join();
        }
        closeFd(stdout_pipe[0]);
        closeFd(stderr_pipe[0]);

        int exit_code = -1;
        if (WIFEXITED(status)) {
            exit_code = WEXITSTATUS(status);
        }

        return SubprocessRun{
            .exit_code   = exit_code,
            .stdout_text = std::move(stdout_text),
            .stderr_text = std::move(stderr_text),
        };
#endif
    }

} // namespace delta::grfx::core
