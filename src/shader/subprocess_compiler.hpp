#ifndef DELTA_GRFX_SHADER_SUBPROCESS_COMPILER_HPP
#define DELTA_GRFX_SHADER_SUBPROCESS_COMPILER_HPP

#include "core/result.hpp"
#include "shader/binding_layout.hpp"
#include "shader/source.hpp"

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace delta::grfx::shader::detail {

    struct ShaderSubprocessCompileDesc {
        std::string_view              tool_name;
        std::string_view              source_kind_name;
        std::filesystem::path         source_path;
        std::filesystem::path         output_path;
        std::filesystem::path         diagnostics_path;
        std::filesystem::path         executable_path;
        bool                          check_executable_path = false;
        std::string_view              required_entry_point;
        std::string                   required_entry_point_empty_message;
        std::vector<std::string>      args;
        std::filesystem::path         glsl_source_path;
        std::string                   empty_glsl_source_message;
        ShaderResourceLayout const   *resource_layout    = nullptr;
        OpenGLShaderBindingMap const *opengl_binding_map = nullptr;
    };

    struct ShaderSubprocessCompileOutput {
        std::filesystem::path  output_path;
        std::string            glsl_source;
        std::string            diagnostics;
        ShaderResourceLayout   resource_layout;
        OpenGLShaderBindingMap opengl_binding_map;
        int                    exit_code = 0;
    };

    using ShaderSubprocessCompileResult = core::Result<ShaderSubprocessCompileOutput>;

    [[nodiscard]] std::string      sanitizedPathToken(std::string token);
    [[nodiscard]] std::string_view shaderStageOption(ShaderStage stage) noexcept;
    [[nodiscard]] std::string      readTextFile(std::filesystem::path const &path);
    void                           writeDiagnosticsFile(std::filesystem::path const &path, std::string_view diagnostics);

    [[nodiscard]] ShaderSubprocessCompileResult runShaderSubprocessCompiler(
        ShaderSubprocessCompileDesc const &desc
    );

} // namespace delta::grfx::shader::detail

#endif // DELTA_GRFX_SHADER_SUBPROCESS_COMPILER_HPP
