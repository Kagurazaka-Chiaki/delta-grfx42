#include "shader/binding_layout.hpp"
#include "shader/slang_compiler.hpp"
#include "shader/slang_toolchain.hpp"
#include "shader/source.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <ios>

namespace delta::grfx::shader {
    namespace {

        [[nodiscard]] std::filesystem::path testRoot() {
            return std::filesystem::temp_directory_path() / "delta_grfx_slang_compiler_tests";
        }

        TEST_CASE("Slang compiler helper exposes stable default paths") {
            CHECK(defaultSlangOutputDirectory().filename() == "delta_grfx_shader_cache");
            CHECK(!defaultSlangExecutablePath().empty());
            CHECK(slangStageOption(ShaderStage::Vertex) == "vertex");
            CHECK(slangStageOption(ShaderStage::Fragment) == "fragment");
            CHECK(slangStageOption(ShaderStage::Compute) == "compute");
        }

        TEST_CASE("Slang compiler helper derives GLSL output path from desc") {
            SlangCompileDesc const desc{
                .source_path      = std::filesystem::path{"content/shaders/primitive.slang"},
                .stage            = ShaderStage::Fragment,
                .entry_point      = "PSMain",
                .output_directory = std::filesystem::path{"cache"},
                .executable_path  = {},
            };

            std::filesystem::path const output_path = slangGlslOutputPath(desc);

            CHECK(output_path.parent_path() == std::filesystem::path{"cache"});
            CHECK(output_path.filename() == "primitive.PSMain.fragment.glsl");
        }

        TEST_CASE("Slang compiler reports missing source file") {
            std::filesystem::path const root = testRoot();
            std::filesystem::remove_all(root);
            std::filesystem::create_directories(root);

            SlangCompileDesc const desc{
                .source_path      = root / "missing.slang",
                .stage            = ShaderStage::Vertex,
                .entry_point      = "VSMain",
                .output_directory = root / "cache",
                .executable_path  = {},
            };
            SlangCompileResult const result = compileSlangToGlsl(desc);

            CHECK_FALSE(core::ok(result));
            if (!core::ok(result)) {
                CHECK(result.error().code == core::ErrorCode::FileNotFound);
                CHECK(result.error().message.find("Slang source file does not exist") != std::string::npos);
            }

            std::filesystem::remove_all(root);
        }

        TEST_CASE("Slang compiler reports empty entry point after source validation") {
            std::filesystem::path const root = testRoot() / "empty_entry";
            std::filesystem::remove_all(root);
            std::filesystem::create_directories(root);

            std::filesystem::path const source_path = root / "valid.slang";
            {
                std::ofstream output{source_path, std::ios::out | std::ios::binary};
                output << "[shader(\"fragment\")]\n"
                          "float4 PSMain() : SV_Target { return float4(1.0); }\n";
            }

            SlangCompileResult const result = compileSlangToGlsl(
                {
                    .source_path      = source_path,
                    .stage            = ShaderStage::Fragment,
                    .entry_point      = {},
                    .output_directory = root / "cache",
                    .executable_path  = {},
                }
            );

            CHECK_FALSE(core::ok(result));
            if (!core::ok(result)) {
                CHECK(result.error().code == core::ErrorCode::InvalidArgument);
                CHECK(result.error().message.find("Slang entry point is empty") != std::string::npos);
            }

            std::filesystem::remove_all(root);
        }

        TEST_CASE("Slang compiler compiles primitive shader through slangc") {
            std::filesystem::path const root = testRoot() / "primitive_compile";
            std::filesystem::remove_all(root);

            std::filesystem::path const source_path   = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} / "shaders" /
                                                        "primitive.slang";
            SlangCompileResult const    vertex_result = compileSlangToGlsl(
                {
                    .source_path        = source_path,
                    .stage              = ShaderStage::Vertex,
                    .entry_point        = "VSMain",
                    .output_directory   = root,
                    .executable_path    = {},
                    .resource_layout    = &kPrimitiveShaderResourceLayout,
                    .opengl_binding_map = &kPrimitiveSlangOpenGLBindingMap,
                }
            );
            SlangCompileResult const fragment_result = compileSlangToGlsl(
                {
                    .source_path        = source_path,
                    .stage              = ShaderStage::Fragment,
                    .entry_point        = "PSMain",
                    .output_directory   = root,
                    .executable_path    = {},
                    .resource_layout    = &kPrimitiveShaderResourceLayout,
                    .opengl_binding_map = &kPrimitiveSlangOpenGLBindingMap,
                }
            );

            if (!core::ok(vertex_result) || !core::ok(fragment_result)) {
                bool const compiler_missing =
                    (!core::ok(vertex_result) && vertex_result.error().code == core::ErrorCode::IoError) ||
                    (!core::ok(fragment_result) && fragment_result.error().code == core::ErrorCode::IoError);
                if (compiler_missing) {
                    MESSAGE("Skipping primitive Slang compile test because slangc is not runnable in this environment.");
                    std::filesystem::remove_all(root);
                    return;
                }
            }

            CHECK(core::ok(vertex_result));
            CHECK(core::ok(fragment_result));
            if (!core::ok(vertex_result) || !core::ok(fragment_result)) {
                if (!core::ok(vertex_result)) {
                    MESSAGE(vertex_result.error().message);
                }
                if (!core::ok(fragment_result)) {
                    MESSAGE(fragment_result.error().message);
                }
                std::filesystem::remove_all(root);
                return;
            }

            CHECK(vertex_result->glsl_source.find("#version 450") != std::string::npos);
            CHECK(vertex_result->glsl_source.find("block_SLANG_ParameterGroup_ViewUniformBlock") != std::string::npos);
            CHECK(std::filesystem::exists(vertex_result->output_path.parent_path() / "primitive.VSMain.vertex.glsl.log"));
            CHECK(fragment_result->glsl_source.find("#version 450") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("uniform sampler2D base_color_texture_0") != std::string::npos);
            CHECK(
                std::filesystem::exists(fragment_result->output_path.parent_path() / "primitive.PSMain.fragment.glsl.log")
            );

            OpenGLUniformBlockBinding const *primitive_uniform = findOpenGLUniformBlock(
                fragment_result->opengl_binding_map,
                "PrimitiveUniformBlock"
            );
            CHECK(primitive_uniform != nullptr);
            if (primitive_uniform != nullptr) {
                CHECK(primitive_uniform->binding_slot == 1U);
                CHECK(primitive_uniform->glsl_name == "block_SLANG_ParameterGroup_PrimitiveUniformBlock_0");
            }

            OpenGLSampledTextureBinding const *base_color_texture = findOpenGLSampledTexture(
                fragment_result->opengl_binding_map,
                "base_color_texture"
            );
            CHECK(base_color_texture != nullptr);
            if (base_color_texture != nullptr) {
                CHECK(base_color_texture->texture_unit == 0U);
                CHECK(base_color_texture->glsl_name == "base_color_texture_0");
            }

            std::filesystem::remove_all(root);
        }

    } // namespace
} // namespace delta::grfx::shader
