#ifndef DELTA_GRFX_RENDER_PIPELINE_STATIC_MESH_SHADERS_HPP
#define DELTA_GRFX_RENDER_PIPELINE_STATIC_MESH_SHADERS_HPP

#include "core/result.hpp"
#include "render/core/debug_options.hpp"
#include "shader/binding_layout.hpp"
#include "shader/source.hpp"

#include <filesystem>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::render {

    struct StaticMeshShaderSourceSelection {
        shader::ShaderSourceRef        vertex_shader;
        shader::ShaderSourceRef        fragment_shader;
        shader::ShaderResourceLayout   resource_layout;
        shader::OpenGLShaderBindingMap binding_map_override;
    };

    struct StaticMeshShaderSources {
        shader::ShaderSourceRef        vertex_shader;
        shader::ShaderSourceRef        fragment_shader;
        std::filesystem::path          vertex_source_path;
        std::filesystem::path          fragment_source_path;
        shader::ShaderResourceLayout   resource_layout;
        shader::OpenGLShaderBindingMap binding_map_override;
    };

    using StaticMeshShaderSourcesResult = core::Result<StaticMeshShaderSources>;

    [[nodiscard]] StaticMeshShaderSourceSelection selectStaticMeshShaderSources(
        shader::ShaderToolchain   shader_toolchain,
        RenderDebugOptions const &debug_options
    );

    [[nodiscard]] StaticMeshShaderSourcesResult resolveStaticMeshShaderSources(
        asset::AssetServer const &asset_server,
        shader::ShaderToolchain   shader_toolchain,
        RenderDebugOptions const &debug_options
    );

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_PIPELINE_STATIC_MESH_SHADERS_HPP
