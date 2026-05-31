#include "asset/material/material_asset.hpp"
#include "math/vector.hpp"
#include "render/resource/render_resource_registry.hpp"
#include "shader/source.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] ShaderModuleDesc shaderDesc(
            shader::ShaderStage    stage,
            char const            *uri,
            shader::ShaderLanguage language = shader::ShaderLanguage::Glsl
        ) {
            return ShaderModuleDesc{.stage = stage, .language = language, .uri = uri, .source = {}};
        }

        TEST_CASE("RenderResourceRegistry creates semantic shader pipeline and material handles") {
            RenderResourceRegistry registry;

            ShaderModuleHandle const vertex_shader =
                registry.createShaderModule(shaderDesc(shader::ShaderStage::Vertex, "shader://test.vert.glsl"));
            ShaderModuleHandle const fragment_shader =
                registry.createShaderModule(shaderDesc(shader::ShaderStage::Fragment, "shader://test.frag.glsl"));
            GraphicsPipelineHandle const pipeline = registry.createGraphicsPipeline(
                GraphicsPipelineDesc{
                    .vertex_shader      = vertex_shader,
                    .fragment_shader    = fragment_shader,
                    .depth_test_enabled = true,
                }
            );
            MaterialHandle const material = registry.createMaterial(
                MaterialDesc{
                    .pipeline   = pipeline,
                    .base_color = {0.25F, 0.5F, 0.75F, 1.0F},
                    .alpha_mode = asset::material::MaterialAlphaMode::Opaque,
            }
            );

            CHECK(vertex_shader.isValid());
            CHECK(fragment_shader.isValid());
            CHECK(pipeline.isValid());
            CHECK(material.isValid());
        }

        TEST_CASE("render material desc is derived from asset material data") {
            asset::material::MaterialAsset const asset_material{
                .name             = "Tinted",
                .base_color       = {0.25F, 0.5F, 0.75F, 1.0F},
                .metallic_factor  = 0.5F,
                .roughness_factor = 0.25F,
                .alpha_mode       = asset::material::MaterialAlphaMode::Opaque,
            };

            MaterialDesc const desc = materialDescFrom(asset_material);

            CHECK_FALSE(desc.pipeline.isValid());
            CHECK(desc.base_color == math::Vec4{0.25F, 0.5F, 0.75F, 1.0F});
            CHECK(desc.metallic_factor == 0.5F);
            CHECK(desc.roughness_factor == 0.25F);
            CHECK(desc.alpha_mode == asset::material::MaterialAlphaMode::Opaque);
        }

        TEST_CASE("RenderResourceRegistry rejects incomplete semantic resource descriptions") {
            RenderResourceRegistry registry;

            CHECK_FALSE(registry.createShaderModule(ShaderModuleDesc{}).isValid());
            CHECK_FALSE(registry.createGraphicsPipeline(GraphicsPipelineDesc{}).isValid());
            CHECK_FALSE(
                registry.createMaterial(MaterialDesc{.pipeline = GraphicsPipelineHandle{.id = 42}}).isValid()
            );
        }

        TEST_CASE("RenderResourceRegistry rejects Slang shader modules in the runtime path") {
            RenderResourceRegistry registry;

            ShaderModuleHandle const slang_shader = registry.createShaderModule(
                shaderDesc(shader::ShaderStage::Vertex, "shader://legacy.slang", shader::ShaderLanguage::Slang)
            );

            CHECK_FALSE(slang_shader.isValid());
            CHECK_FALSE(
                registry
                    .createGraphicsPipeline(
                        GraphicsPipelineDesc{
                            .vertex_shader   = slang_shader,
                            .fragment_shader = ShaderModuleHandle{.id = 42},
                        }
                    )
                    .isValid()
            );
        }

        TEST_CASE("RenderResourceRegistry rejects graphics pipelines with unknown shader handles") {
            RenderResourceRegistry registry;

            CHECK_FALSE(
                registry
                    .createGraphicsPipeline(
                        GraphicsPipelineDesc{
                            .vertex_shader   = ShaderModuleHandle{.id = 41},
                            .fragment_shader = ShaderModuleHandle{.id = 42},
                        }
                    )
                    .isValid()
            );
        }

        TEST_CASE("RenderResourceRegistry rejects graphics pipelines with wrong shader stages") {
            RenderResourceRegistry registry;

            ShaderModuleHandle const fragment_shader =
                registry.createShaderModule(shaderDesc(shader::ShaderStage::Fragment, "shader://test.frag.glsl"));
            ShaderModuleHandle const vertex_shader =
                registry.createShaderModule(shaderDesc(shader::ShaderStage::Vertex, "shader://test.vert.glsl"));

            CHECK_FALSE(
                registry
                    .createGraphicsPipeline(
                        GraphicsPipelineDesc{
                            .vertex_shader   = fragment_shader,
                            .fragment_shader = vertex_shader,
                        }
                    )
                    .isValid()
            );
        }

        TEST_CASE("RenderResourceRegistry clear releases semantic resource handles") {
            RenderResourceRegistry registry;

            ShaderModuleHandle const vertex_shader =
                registry.createShaderModule(shaderDesc(shader::ShaderStage::Vertex, "shader://test.vert.glsl"));
            ShaderModuleHandle const fragment_shader =
                registry.createShaderModule(shaderDesc(shader::ShaderStage::Fragment, "shader://test.frag.glsl"));
            GraphicsPipelineHandle const pipeline = registry.createGraphicsPipeline(
                GraphicsPipelineDesc{
                    .vertex_shader   = vertex_shader,
                    .fragment_shader = fragment_shader,
                }
            );
            CHECK(pipeline.isValid());

            registry.clear();

            CHECK_FALSE(registry.createMaterial(MaterialDesc{.pipeline = pipeline}).isValid());
            CHECK(
                registry.createShaderModule(shaderDesc(shader::ShaderStage::Vertex, "shader://after-clear.vert.glsl"))
                    .id == 1
            );
        }

    } // namespace
} // namespace delta::grfx::render
