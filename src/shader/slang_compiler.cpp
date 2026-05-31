#include "shader/slang_compiler.hpp"

#include "shader/slang_toolchain.hpp"
#include "shader/subprocess_compiler.hpp"

#include <filesystem>
#include <string>
#include <utility>

namespace delta::grfx::shader {
    namespace {

        [[nodiscard]] std::filesystem::path outputDirectoryFor(SlangCompileDesc const &desc) {
            if (!desc.output_directory.empty()) {
                return desc.output_directory;
            }
            return defaultSlangOutputDirectory();
        }

        [[nodiscard]] std::filesystem::path executablePathFor(SlangCompileDesc const &desc) {
            if (!desc.executable_path.empty()) {
                return desc.executable_path;
            }
            return defaultSlangExecutablePath();
        }

        [[nodiscard]] std::filesystem::path diagnosticsPathFor(SlangCompileDesc const &desc) {
            std::filesystem::path const output_path = slangGlslOutputPath(desc);
            return output_path.parent_path() / (output_path.filename().string() + ".log");
        }

        [[nodiscard]] SlangCompileOutput slangCompileOutputFrom(detail::ShaderSubprocessCompileOutput output) {
            return SlangCompileOutput{
                .output_path        = std::move(output.output_path),
                .glsl_source        = std::move(output.glsl_source),
                .diagnostics        = std::move(output.diagnostics),
                .resource_layout    = std::move(output.resource_layout),
                .opengl_binding_map = std::move(output.opengl_binding_map),
                .exit_code          = output.exit_code,
            };
        }

    } // namespace

    std::filesystem::path defaultSlangOutputDirectory() {
        return std::filesystem::temp_directory_path() / "delta_grfx_shader_cache";
    }

    std::string_view slangStageOption(ShaderStage stage) noexcept {
        return detail::shaderStageOption(stage);
    }

    std::filesystem::path slangGlslOutputPath(SlangCompileDesc const &desc) {
        std::string const source_stem = detail::sanitizedPathToken(desc.source_path.stem().string());
        std::string const entry       = detail::sanitizedPathToken(desc.entry_point);
        std::string const stage       = std::string{slangStageOption(desc.stage)};
        return outputDirectoryFor(desc) / (source_stem + "." + entry + "." + stage + ".glsl");
    }

    SlangCompileResult compileSlangToGlsl(SlangCompileDesc const &desc) {
        std::filesystem::path const output_path      = slangGlslOutputPath(desc);
        std::filesystem::path const diagnostics_path = diagnosticsPathFor(desc);
        std::filesystem::path const executable_path  = executablePathFor(desc);

        detail::ShaderSubprocessCompileResult const result = detail::runShaderSubprocessCompiler(
            {
                .tool_name                          = "slangc",
                .source_kind_name                   = "Slang",
                .source_path                        = desc.source_path,
                .output_path                        = output_path,
                .diagnostics_path                   = diagnostics_path,
                .executable_path                    = executable_path,
                .check_executable_path              = isExplicitSlangCompilerPath(executable_path),
                .required_entry_point               = desc.entry_point,
                .required_entry_point_empty_message = "Slang entry point is empty.",
                .args                               = {
                                                       executable_path.string(),
                                                       "-target",
                                                       "glsl",
                                                       "-profile",
                                                       "glsl_450",
                                                       "-entry",
                                                       desc.entry_point,
                                                       "-stage",
                                                       std::string{slangStageOption(desc.stage)},
                                                       "-o",
                                                       output_path.string(),
                                                       desc.source_path.string(),
                                                       },
                .glsl_source_path          = output_path,
                .empty_glsl_source_message = "slangc did not produce GLSL output: " + output_path.string(),
                .resource_layout           = desc.resource_layout,
                .opengl_binding_map        = desc.opengl_binding_map,
        }
        );
        if (!core::ok(result)) {
            return core::fail(result.error());
        }

        return slangCompileOutputFrom(std::move(*result));
    }

} // namespace delta::grfx::shader
