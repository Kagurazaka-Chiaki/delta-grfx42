#include "render/pipeline/static_mesh_program.hpp"

#include "shader/binding_layout.hpp"
#include "shader/glsl_compiler.hpp"
#include "shader/slang_compiler.hpp"
#include "shader/source.hpp"

#include <string>

namespace delta::grfx::render {
    namespace {

        struct StaticMeshStageCompileOutput {
            std::string                    glsl_source;
            shader::OpenGLShaderBindingMap opengl_binding_map;
        };

        using StaticMeshStageCompileResult = core::Result<StaticMeshStageCompileOutput>;

        [[nodiscard]] bool bindingMapHasUniformBlock(
            shader::OpenGLShaderBindingMap const &binding_map,
            std::string_view                      resource_name
        ) {
            return shader::findOpenGLUniformBlock(binding_map, resource_name) != nullptr;
        }

        [[nodiscard]] bool bindingMapHasSampledTexture(
            shader::OpenGLShaderBindingMap const &binding_map,
            std::string_view                      resource_name
        ) {
            return shader::findOpenGLSampledTexture(binding_map, resource_name) != nullptr;
        }

        [[nodiscard]] shader::OpenGLShaderBindingMap mergeStaticMeshStageBindingMaps(
            shader::OpenGLShaderBindingMap const &lhs,
            shader::OpenGLShaderBindingMap const &rhs
        ) {
            shader::OpenGLShaderBindingMap result{
                .name             = lhs.name.empty() ? rhs.name : lhs.name,
                .uniform_blocks   = {},
                .sampled_textures = {},
            };
            for (shader::OpenGLUniformBlockBinding const &binding: lhs.uniform_blocks) {
                result.uniform_blocks.push_back(binding);
            }
            for (shader::OpenGLUniformBlockBinding const &binding: rhs.uniform_blocks) {
                if (!bindingMapHasUniformBlock(result, binding.resource_name)) {
                    result.uniform_blocks.push_back(binding);
                }
            }
            for (shader::OpenGLSampledTextureBinding const &binding: lhs.sampled_textures) {
                result.sampled_textures.push_back(binding);
            }
            for (shader::OpenGLSampledTextureBinding const &binding: rhs.sampled_textures) {
                if (!bindingMapHasSampledTexture(result, binding.resource_name)) {
                    result.sampled_textures.push_back(binding);
                }
            }
            return result;
        }

        [[nodiscard]] StaticMeshStageCompileResult compileStaticMeshStage(
            shader::ShaderSourceRef const        &shader_ref,
            std::filesystem::path const          &source_path,
            shader::ShaderResourceLayout const   &resource_layout,
            shader::OpenGLShaderBindingMap const &binding_map
        ) {
            switch (shader_ref.toolchain) {
                case shader::ShaderToolchain::Glsl: {
                    shader::GlslCompileResult const result = shader::compileGlsl(
                        {
                            .source_path        = source_path,
                            .stage              = shader_ref.stage,
                            .output_directory   = {},
                            .executable_path    = {},
                            .resource_layout    = &resource_layout,
                            .opengl_binding_map = &binding_map,
                        }
                    );
                    if (!core::ok(result)) {
                        return core::fail(result.error());
                    }
                    return StaticMeshStageCompileOutput{
                        .glsl_source        = result->glsl_source,
                        .opengl_binding_map = result->opengl_binding_map,
                    };
                }
                case shader::ShaderToolchain::Slang: {
                    shader::SlangCompileResult const result = shader::compileSlangToGlsl(
                        {
                            .source_path        = source_path,
                            .stage              = shader_ref.stage,
                            .entry_point        = shader_ref.entry_point,
                            .output_directory   = {},
                            .executable_path    = {},
                            .resource_layout    = &resource_layout,
                            .opengl_binding_map = &binding_map,
                        }
                    );
                    if (!core::ok(result)) {
                        return core::fail(result.error());
                    }
                    return StaticMeshStageCompileOutput{
                        .glsl_source        = result->glsl_source,
                        .opengl_binding_map = result->opengl_binding_map,
                    };
                }
            }

            return core::fail(core::ErrorCode::UnsupportedOperation, "Unknown static mesh shader toolchain.");
        }

    } // namespace

    core::Status createStaticMeshPipelineProgram(
        StaticMeshShaderSources const &sources,
        rhi::GraphicsPipeline         &pipeline,
        rhi::RasterState               raster_state
    ) {
        StaticMeshStageCompileResult const vertex_shader = compileStaticMeshStage(
            sources.vertex_shader,
            sources.vertex_source_path,
            sources.resource_layout,
            sources.binding_map_override
        );
        if (!core::ok(vertex_shader)) {
            return core::fail(
                vertex_shader.error().code,
                "Failed to compile primitive vertex shader '" + sources.vertex_shader.canonical_uri +
                    "': " + vertex_shader.error().message
            );
        }

        StaticMeshStageCompileResult const fragment_shader = compileStaticMeshStage(
            sources.fragment_shader,
            sources.fragment_source_path,
            sources.resource_layout,
            sources.binding_map_override
        );
        if (!core::ok(fragment_shader)) {
            return core::fail(
                fragment_shader.error().code,
                "Failed to compile primitive fragment shader '" + sources.fragment_shader.canonical_uri +
                    "': " + fragment_shader.error().message
            );
        }

        shader::OpenGLShaderBindingMap const binding_map = mergeStaticMeshStageBindingMaps(
            vertex_shader->opengl_binding_map,
            fragment_shader->opengl_binding_map
        );
        core::Status pipeline_status = pipeline.create(
            {
                .vertex_source   = vertex_shader->glsl_source.c_str(),
                .fragment_source = fragment_shader->glsl_source.c_str(),
                .topology        = rhi::PrimitiveTopology::TriangleList,
                .depth_state     = {
                                    .test_enabled  = true,
                                    .write_enabled = true,
                                    .compare_op    = rhi::DepthCompareOp::Less,
                                    },
                .raster_state       = raster_state,
                .opengl_binding_map = &binding_map,
        }
        );
        if (!core::ok(pipeline_status)) {
            return core::fail(
                pipeline_status.error().code,
                "Failed to create static mesh draw graphics pipeline: " + pipeline_status.error().message
            );
        }

        return {};
    }

} // namespace delta::grfx::render
