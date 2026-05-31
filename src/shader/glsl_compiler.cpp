#include "shader/glsl_compiler.hpp"

#include "shader/glsl_toolchain.hpp"
#include "shader/subprocess_compiler.hpp"

#include <filesystem>
#include <string>
#include <utility>

namespace delta::grfx::shader {
    namespace {

        [[nodiscard]] std::filesystem::path outputDirectoryFor(GlslCompileDesc const &desc) {
            if (!desc.output_directory.empty()) {
                return desc.output_directory;
            }
            return defaultGlslOutputDirectory();
        }

        [[nodiscard]] std::filesystem::path executablePathFor(GlslCompileDesc const &desc) {
            if (!desc.executable_path.empty()) {
                return desc.executable_path;
            }
            return defaultGlslCompilerExecutablePath();
        }

        [[nodiscard]] std::filesystem::path diagnosticsPathFor(GlslCompileDesc const &desc) {
            std::filesystem::path const output_path = glslSpirvOutputPath(desc);
            return output_path.parent_path() / (output_path.filename().string() + ".log");
        }

        [[nodiscard]] GlslCompileOutput glslCompileOutputFrom(detail::ShaderSubprocessCompileOutput output) {
            return GlslCompileOutput{
                .output_path        = std::move(output.output_path),
                .glsl_source        = std::move(output.glsl_source),
                .diagnostics        = std::move(output.diagnostics),
                .resource_layout    = std::move(output.resource_layout),
                .opengl_binding_map = std::move(output.opengl_binding_map),
                .exit_code          = output.exit_code,
            };
        }

    } // namespace

    std::filesystem::path defaultGlslOutputDirectory() {
        return std::filesystem::temp_directory_path() / "delta_grfx_shader_cache";
    }

    std::string_view glslStageOption(ShaderStage stage) noexcept {
        return detail::shaderStageOption(stage);
    }

    std::filesystem::path glslSpirvOutputPath(GlslCompileDesc const &desc) {
        std::string const source_stem = detail::sanitizedPathToken(desc.source_path.stem().string());
        std::string const stage       = std::string{glslStageOption(desc.stage)};
        return outputDirectoryFor(desc) / (source_stem + "." + stage + ".spv");
    }

    GlslCompileResult compileGlsl(GlslCompileDesc const &desc) {
        std::filesystem::path const output_path      = glslSpirvOutputPath(desc);
        std::filesystem::path const diagnostics_path = diagnosticsPathFor(desc);
        std::filesystem::path const executable_path  = executablePathFor(desc);

        detail::ShaderSubprocessCompileResult const result = detail::runShaderSubprocessCompiler(
            {
                .tool_name                          = "glslc",
                .source_kind_name                   = "GLSL",
                .source_path                        = desc.source_path,
                .output_path                        = output_path,
                .diagnostics_path                   = diagnostics_path,
                .executable_path                    = executable_path,
                .check_executable_path              = isExplicitGlslCompilerPath(executable_path),
                .required_entry_point               = {},
                .required_entry_point_empty_message = {},
                .args                               = {
                                                       executable_path.string(),
                                                       "--target-env=opengl",
                                                       "-fshader-stage=" + std::string{glslStageOption(desc.stage)},
                                                       "-o",
                                                       output_path.string(),
                                                       desc.source_path.string(),
                                                       },
                .glsl_source_path          = desc.source_path,
                .empty_glsl_source_message = "GLSL source file is empty: " + desc.source_path.string(),
                .resource_layout           = desc.resource_layout,
                .opengl_binding_map        = desc.opengl_binding_map,
        }
        );
        if (!core::ok(result)) {
            return core::fail(result.error());
        }

        return glslCompileOutputFrom(std::move(*result));
    }

} // namespace delta::grfx::shader
