#ifndef DELTA_GRFX_SHADER_GLSL_COMPILER_HPP
#define DELTA_GRFX_SHADER_GLSL_COMPILER_HPP

#include "core/result.hpp"
#include "shader/binding_layout.hpp"
#include "shader/source.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace delta::grfx::shader {

    struct GlslCompileDesc {
        std::filesystem::path         source_path;
        ShaderStage                   stage = ShaderStage::Vertex;
        std::filesystem::path         output_directory;
        std::filesystem::path         executable_path;
        ShaderResourceLayout const   *resource_layout    = nullptr;
        OpenGLShaderBindingMap const *opengl_binding_map = nullptr;
    };

    struct GlslCompileOutput {
        std::filesystem::path  output_path;
        std::string            glsl_source;
        std::string            diagnostics;
        ShaderResourceLayout   resource_layout;
        OpenGLShaderBindingMap opengl_binding_map;
        int                    exit_code = 0;
    };

    using GlslCompileResult = core::Result<GlslCompileOutput>;

    [[nodiscard]] std::filesystem::path defaultGlslOutputDirectory();
    [[nodiscard]] std::string_view      glslStageOption(ShaderStage stage) noexcept;
    [[nodiscard]] std::filesystem::path glslSpirvOutputPath(GlslCompileDesc const &desc);
    [[nodiscard]] GlslCompileResult     compileGlsl(GlslCompileDesc const &desc);

} // namespace delta::grfx::shader

#endif // DELTA_GRFX_SHADER_GLSL_COMPILER_HPP
