#ifndef DELTA_GRFX_SHADER_SLANG_COMPILER_HPP
#define DELTA_GRFX_SHADER_SLANG_COMPILER_HPP

#include "core/result.hpp"
#include "shader/binding_layout.hpp"
#include "shader/source.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace delta::grfx::shader {

    struct SlangCompileDesc {
        std::filesystem::path         source_path;
        ShaderStage                   stage       = ShaderStage::Vertex;
        std::string                   entry_point = "main";
        std::filesystem::path         output_directory;
        std::filesystem::path         executable_path;
        ShaderResourceLayout const   *resource_layout    = nullptr;
        OpenGLShaderBindingMap const *opengl_binding_map = nullptr;
    };

    struct SlangCompileOutput {
        std::filesystem::path  output_path;
        std::string            glsl_source;
        std::string            diagnostics;
        ShaderResourceLayout   resource_layout;
        OpenGLShaderBindingMap opengl_binding_map;
        int                    exit_code = 0;
    };

    using SlangCompileResult = core::Result<SlangCompileOutput>;

    [[nodiscard]] std::filesystem::path defaultSlangOutputDirectory();
    [[nodiscard]] std::string_view      slangStageOption(ShaderStage stage) noexcept;
    [[nodiscard]] std::filesystem::path slangGlslOutputPath(SlangCompileDesc const &desc);
    [[nodiscard]] SlangCompileResult    compileSlangToGlsl(SlangCompileDesc const &desc);

} // namespace delta::grfx::shader

#endif // DELTA_GRFX_SHADER_SLANG_COMPILER_HPP
