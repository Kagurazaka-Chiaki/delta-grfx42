#include "render/pipeline/static_mesh_shaders.hpp"

#include "asset/asset_server.hpp"

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] shader::OpenGLShaderBindingMap debugNormalColorBindingMap() {
            return shader::OpenGLShaderBindingMap{
                .name           = "static-mesh-debug-normal-color",
                .uniform_blocks = {
                                   {
                                   .resource_name = "ViewUniformBlock",
                                   .glsl_name     = "ViewUniformBlock",
                                   .binding_slot  = 0,
                                   .stages        = shader::ShaderStageMask::Vertex,
                                   },
                                   {
                                   .resource_name = "PrimitiveUniformBlock",
                                   .glsl_name     = "PrimitiveUniformBlock",
                                   .binding_slot  = 1,
                                   .stages        = shader::ShaderStageMask::All,
                                   },
                                   },
                .sampled_textures = {  },
            };
        }

        [[nodiscard]] shader::ShaderSourceRef staticMeshVertexShaderRef(
            shader::ShaderToolchain   shader_toolchain,
            RenderDebugOptions const &debug_options
        ) {
            if (debug_options.static_mesh_vertex_shader.has_value()) {
                return *debug_options.static_mesh_vertex_shader;
            }

            if (debug_options.static_mesh_shader == StaticMeshShaderVariant::DebugNormalColor) {
                return shader::shaderSourceRef(
                    shader::ShaderStage::Vertex,
                    "shader://static_mesh_debug.vert.glsl",
                    shader::ShaderLanguage::Glsl,
                    "main",
                    shader::ShaderToolchain::Glsl
                );
            }
            if (debug_options.static_mesh_shader == StaticMeshShaderVariant::FlatLit) {
                return shader::shaderSourceRef(
                    shader::ShaderStage::Vertex,
                    "shader://static_mesh_flat.vert.glsl",
                    shader::ShaderLanguage::Glsl,
                    "main",
                    shader::ShaderToolchain::Glsl
                );
            }
            if (usesPbrStaticMeshResources(debug_options.static_mesh_shader)) {
                return shader::shaderSourceRef(
                    shader::ShaderStage::Vertex,
                    "shader://static_mesh_pbr.vert.glsl",
                    shader::ShaderLanguage::Glsl,
                    "main",
                    shader::ShaderToolchain::Glsl
                );
            }

            switch (shader_toolchain) {
                case shader::ShaderToolchain::Glsl:
                    return shader::shaderSourceRef(
                        shader::ShaderStage::Vertex,
                        "shader://primitive.vert.glsl",
                        shader::ShaderLanguage::Glsl,
                        "main",
                        shader_toolchain
                    );
                case shader::ShaderToolchain::Slang:
                    return shader::shaderSourceRef(
                        shader::ShaderStage::Vertex,
                        "shader://primitive.slang",
                        shader::ShaderLanguage::Slang,
                        "VSMain",
                        shader_toolchain
                    );
            }

            return {};
        }

        [[nodiscard]] shader::ShaderSourceRef staticMeshFragmentShaderRef(
            shader::ShaderToolchain   shader_toolchain,
            RenderDebugOptions const &debug_options
        ) {
            if (debug_options.static_mesh_fragment_shader.has_value()) {
                return *debug_options.static_mesh_fragment_shader;
            }

            if (debug_options.static_mesh_shader == StaticMeshShaderVariant::DebugNormalColor) {
                return shader::shaderSourceRef(
                    shader::ShaderStage::Fragment,
                    "shader://static_mesh_debug.frag.glsl",
                    shader::ShaderLanguage::Glsl,
                    "main",
                    shader::ShaderToolchain::Glsl
                );
            }
            if (debug_options.static_mesh_shader == StaticMeshShaderVariant::FlatLit) {
                return shader::shaderSourceRef(
                    shader::ShaderStage::Fragment,
                    "shader://static_mesh_flat.frag.glsl",
                    shader::ShaderLanguage::Glsl,
                    "main",
                    shader::ShaderToolchain::Glsl
                );
            }
            if (debug_options.static_mesh_shader == StaticMeshShaderVariant::Pbr) {
                return shader::shaderSourceRef(
                    shader::ShaderStage::Fragment,
                    "shader://static_mesh_pbr.frag.glsl",
                    shader::ShaderLanguage::Glsl,
                    "main",
                    shader::ShaderToolchain::Glsl
                );
            }
            if (debug_options.static_mesh_shader == StaticMeshShaderVariant::PbrReference03) {
                return shader::shaderSourceRef(
                    shader::ShaderStage::Fragment,
                    "shader://static_mesh_pbr_reference03.frag.glsl",
                    shader::ShaderLanguage::Glsl,
                    "main",
                    shader::ShaderToolchain::Glsl
                );
            }

            switch (shader_toolchain) {
                case shader::ShaderToolchain::Glsl:
                    return shader::shaderSourceRef(
                        shader::ShaderStage::Fragment,
                        "shader://primitive.frag.glsl",
                        shader::ShaderLanguage::Glsl,
                        "main",
                        shader_toolchain
                    );
                case shader::ShaderToolchain::Slang:
                    return shader::shaderSourceRef(
                        shader::ShaderStage::Fragment,
                        "shader://primitive.slang",
                        shader::ShaderLanguage::Slang,
                        "PSMain",
                        shader_toolchain
                    );
            }

            return {};
        }

        [[nodiscard]] shader::OpenGLShaderBindingMap const &staticMeshBindingMapFor(
            shader::ShaderToolchain shader_toolchain,
            StaticMeshShaderVariant shader_variant
        ) {
            static shader::OpenGLShaderBindingMap const debug_binding_map = debugNormalColorBindingMap();
            if (shader_variant == StaticMeshShaderVariant::DebugNormalColor) {
                return debug_binding_map;
            }
            if (shader_variant == StaticMeshShaderVariant::FlatLit) {
                return shader::kPrimitiveOpenGLBindingMap;
            }
            if (usesPbrStaticMeshResources(shader_variant)) {
                return shader::kPrimitivePbrOpenGLBindingMap;
            }

            switch (shader_toolchain) {
                case shader::ShaderToolchain::Glsl:
                    return shader::kPrimitiveOpenGLBindingMap;
                case shader::ShaderToolchain::Slang:
                    return shader::kPrimitiveSlangOpenGLBindingMap;
            }

            return shader::kPrimitiveOpenGLBindingMap;
        }

    } // namespace

    StaticMeshShaderSourceSelection selectStaticMeshShaderSources(
        shader::ShaderToolchain   shader_toolchain,
        RenderDebugOptions const &debug_options
    ) {
        return {
            .vertex_shader        = staticMeshVertexShaderRef(shader_toolchain, debug_options),
            .fragment_shader      = staticMeshFragmentShaderRef(shader_toolchain, debug_options),
            .resource_layout      = usesPbrStaticMeshResources(debug_options.static_mesh_shader)
                                      ? shader::kPrimitivePbrShaderResourceLayout
                                      : shader::kPrimitiveShaderResourceLayout,
            .binding_map_override = staticMeshBindingMapFor(shader_toolchain, debug_options.static_mesh_shader),
        };
    }

    StaticMeshShaderSourcesResult resolveStaticMeshShaderSources(
        asset::AssetServer const &asset_server,
        shader::ShaderToolchain   shader_toolchain,
        RenderDebugOptions const &debug_options
    ) {
        StaticMeshShaderSourceSelection const selection = selectStaticMeshShaderSources(shader_toolchain, debug_options);

        asset::AssetResolveResult const vertex_shader = asset_server.resolveUri(selection.vertex_shader.canonical_uri);
        if (!core::ok(vertex_shader)) {
            return core::fail(
                vertex_shader.error().code,
                "Failed to resolve primitive shader '" + selection.vertex_shader.canonical_uri +
                    "': " + vertex_shader.error().message
            );
        }

        asset::AssetResolveResult const fragment_shader = asset_server.resolveUri(selection.fragment_shader.canonical_uri);
        if (!core::ok(fragment_shader)) {
            return core::fail(
                fragment_shader.error().code,
                "Failed to resolve primitive shader '" + selection.fragment_shader.canonical_uri +
                    "': " + fragment_shader.error().message
            );
        }

        return StaticMeshShaderSources{
            .vertex_shader        = selection.vertex_shader,
            .fragment_shader      = selection.fragment_shader,
            .vertex_source_path   = vertex_shader->resolved_path,
            .fragment_source_path = fragment_shader->resolved_path,
            .resource_layout      = selection.resource_layout,
            .binding_map_override = selection.binding_map_override,
        };
    }

} // namespace delta::grfx::render
