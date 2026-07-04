#include "shader/subprocess_compiler.hpp"

#include "core/subprocess.hpp"

#include <cctype>
#include <filesystem>
#include <fstream>
#include <ios>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace delta::grfx::shader::detail {
    namespace {

        [[nodiscard]] bool writeTextFile(std::filesystem::path const &path, std::string_view text) {
            std::ofstream output{path, std::ios::out | std::ios::binary | std::ios::trunc};
            if (!output) {
                return false;
            }

            output << text;
            return output.good();
        }

        [[nodiscard]] core::Result<bool> pathExists(std::filesystem::path const &path, std::string_view purpose) {
            std::error_code error_code;
            bool const      exists = std::filesystem::exists(path, error_code);
            if (error_code) {
                return core::fail(
                    core::ErrorCode::IoError,
                    "Failed to inspect " + std::string{purpose} + ": " + error_code.message()
                );
            }
            return exists;
        }

        [[nodiscard]] std::string diagnosticsFrom(core::SubprocessRun const &run) {
            std::string diagnostics;
            if (!run.stdout_text.empty()) {
                diagnostics += run.stdout_text;
            }
            if (!run.stderr_text.empty()) {
                if (!diagnostics.empty()) {
                    diagnostics += "\n";
                }
                diagnostics += run.stderr_text;
            }
            return diagnostics;
        }

        [[nodiscard]] core::Result<ShaderResourceLayout> resourceLayoutFor(
            ShaderResourceLayout const *resource_layout
        ) {
            if (resource_layout == nullptr) {
                return ShaderResourceLayout{};
            }

            core::Status const status = validateShaderResourceLayout(*resource_layout);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            return *resource_layout;
        }

        [[nodiscard]] core::Result<OpenGLShaderBindingMap> openglBindingMapFor(
            OpenGLShaderBindingMap const *binding_map
        ) {
            if (binding_map == nullptr) {
                return OpenGLShaderBindingMap{};
            }

            core::Status const status = validateOpenGLShaderBindingMap(*binding_map);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            return *binding_map;
        }

    } // namespace

    std::string sanitizedPathToken(std::string token) {
        for (char &character: token) {
            unsigned char const value = static_cast<unsigned char>(character);
            if (!std::isalnum(value) && character != '_' && character != '-') {
                character = '_';
            }
        }
        if (token.empty()) {
            return "shader";
        }
        return token;
    }

    std::string_view shaderStageOption(ShaderStage stage) noexcept {
        switch (stage) {
            case ShaderStage::Vertex:
                return "vertex";
            case ShaderStage::Fragment:
                return "fragment";
            case ShaderStage::Compute:
                return "compute";
        }

        return "unknown";
    }

    std::string readTextFile(std::filesystem::path const &path) {
        std::ifstream input{path, std::ios::in | std::ios::binary};
        if (!input) {
            return {};
        }

        std::ostringstream stream;
        stream << input.rdbuf();
        return stream.str();
    }

    void writeDiagnosticsFile(std::filesystem::path const &path, std::string_view diagnostics) {
        (void) writeTextFile(path, diagnostics);
    }

    ShaderSubprocessCompileResult runShaderSubprocessCompiler(ShaderSubprocessCompileDesc const &desc) {
        if (desc.source_path.empty()) {
            return core::fail(
                core::ErrorCode::InvalidArgument,
                std::string{desc.source_kind_name} + " source path is empty."
            );
        }

        std::string const        source_file_purpose = std::string{desc.source_kind_name} + " source file";
        core::Result<bool> const source_exists       = pathExists(desc.source_path, source_file_purpose);
        if (!core::ok(source_exists)) {
            return core::fail(source_exists.error());
        }
        if (!*source_exists) {
            return core::fail(
                core::ErrorCode::FileNotFound,
                source_file_purpose + " does not exist: " + desc.source_path.string()
            );
        }
        if (desc.required_entry_point.empty() && !desc.required_entry_point_empty_message.empty()) {
            return core::fail(core::ErrorCode::InvalidArgument, desc.required_entry_point_empty_message);
        }

        if (desc.check_executable_path) {
            std::string const        executable_purpose = std::string{desc.tool_name} + " executable";
            core::Result<bool> const executable_exists  = pathExists(desc.executable_path, executable_purpose);
            if (!core::ok(executable_exists)) {
                return core::fail(executable_exists.error());
            }
            if (!*executable_exists) {
                return core::fail(
                    core::ErrorCode::FileNotFound,
                    executable_purpose + " does not exist: " + desc.executable_path.string()
                );
            }
        }

        core::Result<ShaderResourceLayout> resource_layout = resourceLayoutFor(desc.resource_layout);
        if (!core::ok(resource_layout)) {
            return core::fail(resource_layout.error());
        }
        core::Result<OpenGLShaderBindingMap> opengl_binding_map = openglBindingMapFor(desc.opengl_binding_map);
        if (!core::ok(opengl_binding_map)) {
            return core::fail(opengl_binding_map.error());
        }

        std::error_code error_code;
        std::filesystem::create_directories(desc.output_path.parent_path(), error_code);
        if (error_code) {
            return core::fail(
                core::ErrorCode::IoError,
                "Failed to create " + std::string{desc.source_kind_name} + " output directory: " +
                    error_code.message()
            );
        }

        core::SubprocessRunResult const compile_result = core::runSubprocess(
            {
                .args              = desc.args,
                .working_directory = {},
                .capture_stdout    = true,
                .capture_stderr    = true,
            }
        );
        if (!core::ok(compile_result)) {
            std::string diagnostics = std::string{desc.tool_name} + " executable: " + desc.executable_path.string() +
                                      "\n" + compile_result.error().message;
            writeDiagnosticsFile(desc.diagnostics_path, diagnostics);
            return core::fail(core::ErrorCode::IoError, std::move(diagnostics));
        }

        std::string diagnostics = diagnosticsFrom(*compile_result);
        if (compile_result->exit_code != 0) {
            std::string const executable_diagnostics = std::string{desc.tool_name} +
                                                       " executable: " + desc.executable_path.string();
            if (diagnostics.empty()) {
                diagnostics = executable_diagnostics + "\n" + std::string{desc.tool_name} +
                              " failed with exit code " + std::to_string(compile_result->exit_code) + ".";
            } else {
                diagnostics = executable_diagnostics + "\n" + diagnostics;
            }
            writeDiagnosticsFile(desc.diagnostics_path, diagnostics);
            return core::fail(core::ErrorCode::ParseError, std::move(diagnostics));
        }
        writeDiagnosticsFile(desc.diagnostics_path, diagnostics);

        std::string glsl_source = readTextFile(desc.glsl_source_path);
        if (glsl_source.empty()) {
            diagnostics += diagnostics.empty() ? desc.empty_glsl_source_message
                                               : "\n" + desc.empty_glsl_source_message;
            return core::fail(core::ErrorCode::ParseError, std::move(diagnostics));
        }

        return ShaderSubprocessCompileOutput{
            .output_path        = desc.output_path,
            .glsl_source        = std::move(glsl_source),
            .diagnostics        = std::move(diagnostics),
            .resource_layout    = std::move(*resource_layout),
            .opengl_binding_map = std::move(*opengl_binding_map),
            .exit_code          = compile_result->exit_code,
        };
    }

} // namespace delta::grfx::shader::detail
