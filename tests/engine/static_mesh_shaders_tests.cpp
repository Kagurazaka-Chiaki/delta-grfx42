#include "render/pipeline/static_mesh_shaders.hpp"
#include "shader/binding_layout.hpp"
#include "shader/source.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::render {
    namespace {

        TEST_CASE("static mesh shader selection defaults to PBR") {
            StaticMeshShaderSourceSelection const selection = selectStaticMeshShaderSources(
                shader::ShaderToolchain::Glsl,
                RenderDebugOptions{}
            );

            CHECK(selection.vertex_shader.canonical_uri == "shader://static_mesh_pbr.vert.glsl");
            CHECK(selection.fragment_shader.canonical_uri == "shader://static_mesh_pbr.frag.glsl");
            CHECK(selection.resource_layout.name == "primitive-pbr");
            CHECK(shader::findOpenGLSampledTexture(selection.binding_map_override, "diffuse_irradiance_cubemap") != nullptr);
            CHECK(shader::findOpenGLSampledTexture(selection.binding_map_override, "metallic_roughness_texture") != nullptr);
            CHECK(shader::findOpenGLSampledTexture(selection.binding_map_override, "emissive_texture") != nullptr);
            CHECK(shader::findOpenGLSampledTexture(selection.binding_map_override, "occlusion_texture") != nullptr);
            CHECK(shader::findOpenGLSampledTexture(selection.binding_map_override, "normal_texture") != nullptr);
            CHECK(shader::findOpenGLSampledTexture(selection.binding_map_override, "specular_prefiltered_cubemap") != nullptr);
            CHECK(shader::findOpenGLSampledTexture(selection.binding_map_override, "specular_brdf_lut") != nullptr);
        }

        TEST_CASE("static mesh shader selection supports primitive GLSL") {
            RenderDebugOptions options{};
            options.static_mesh_shader = StaticMeshShaderVariant::Primitive;

            StaticMeshShaderSourceSelection const selection = selectStaticMeshShaderSources(
                shader::ShaderToolchain::Glsl,
                options
            );

            CHECK(selection.vertex_shader.canonical_uri == "shader://primitive.vert.glsl");
            CHECK(selection.fragment_shader.canonical_uri == "shader://primitive.frag.glsl");
            CHECK(selection.vertex_shader.toolchain == shader::ShaderToolchain::Glsl);
            CHECK(selection.resource_layout.name == "primitive");
            CHECK(selection.binding_map_override.name == "primitive");
        }

        TEST_CASE("static mesh shader selection supports primitive Slang") {
            RenderDebugOptions options{};
            options.static_mesh_shader = StaticMeshShaderVariant::Primitive;

            StaticMeshShaderSourceSelection const selection = selectStaticMeshShaderSources(
                shader::ShaderToolchain::Slang,
                options
            );

            CHECK(selection.vertex_shader.canonical_uri == "shader://primitive.slang");
            CHECK(selection.fragment_shader.canonical_uri == "shader://primitive.slang");
            CHECK(selection.vertex_shader.entry_point == "VSMain");
            CHECK(selection.fragment_shader.entry_point == "PSMain");
            CHECK(selection.binding_map_override.name == "primitive-slang");
        }

        TEST_CASE("static mesh shader selection supports flat lit and debug normal variants") {
            RenderDebugOptions flat_lit_options{};
            flat_lit_options.static_mesh_shader = StaticMeshShaderVariant::FlatLit;

            StaticMeshShaderSourceSelection const flat_lit = selectStaticMeshShaderSources(
                shader::ShaderToolchain::Glsl,
                flat_lit_options
            );
            CHECK(flat_lit.vertex_shader.canonical_uri == "shader://static_mesh_flat.vert.glsl");
            CHECK(flat_lit.fragment_shader.canonical_uri == "shader://static_mesh_flat.frag.glsl");
            CHECK(flat_lit.binding_map_override.name == "primitive");

            RenderDebugOptions debug_options{};
            debug_options.static_mesh_shader = StaticMeshShaderVariant::DebugNormalColor;

            StaticMeshShaderSourceSelection const debug = selectStaticMeshShaderSources(
                shader::ShaderToolchain::Glsl,
                debug_options
            );
            CHECK(debug.vertex_shader.canonical_uri == "shader://static_mesh_debug.vert.glsl");
            CHECK(debug.fragment_shader.canonical_uri == "shader://static_mesh_debug.frag.glsl");
            CHECK(debug.binding_map_override.name == "static-mesh-debug-normal-color");
            CHECK(debug.binding_map_override.sampled_textures.empty());
        }

        TEST_CASE("static mesh shader selection respects explicit shader overrides") {
            RenderDebugOptions options{};
            options.static_mesh_shader        = StaticMeshShaderVariant::Pbr;
            options.static_mesh_vertex_shader = shader::shaderSourceRef(
                shader::ShaderStage::Vertex,
                "shader://custom.vert.glsl"
            );
            options.static_mesh_fragment_shader = shader::shaderSourceRef(
                shader::ShaderStage::Fragment,
                "shader://custom.frag.glsl"
            );

            StaticMeshShaderSourceSelection const selection = selectStaticMeshShaderSources(
                shader::ShaderToolchain::Glsl,
                options
            );

            CHECK(selection.vertex_shader.canonical_uri == "shader://custom.vert.glsl");
            CHECK(selection.fragment_shader.canonical_uri == "shader://custom.frag.glsl");
            CHECK(selection.resource_layout.name == "primitive-pbr");
        }

    } // namespace
} // namespace delta::grfx::render
