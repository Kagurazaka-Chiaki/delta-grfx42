#include "render/server/render_server.hpp"
#include "shader/source.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::render {
    namespace {

        TEST_CASE("RenderServer creates semantic shader pipeline and material handles") {
            RenderServer server;

            ShaderModuleHandle const vertex_shader = server.createShaderModule(
                ShaderModuleDesc{.stage = shader::ShaderStage::Vertex, .uri = "shader://test.vert.glsl", .source = {}}
            );
            ShaderModuleHandle const fragment_shader = server.createShaderModule(
                ShaderModuleDesc{.stage = shader::ShaderStage::Fragment, .uri = "shader://test.frag.glsl", .source = {}}
            );
            GraphicsPipelineHandle const pipeline = server.createGraphicsPipeline(
                GraphicsPipelineDesc{
                    .vertex_shader      = vertex_shader,
                    .fragment_shader    = fragment_shader,
                    .depth_test_enabled = true,
                }
            );
            MaterialHandle const material = server.createMaterial(MaterialDesc{.pipeline = pipeline});

            CHECK(vertex_shader.isValid());
            CHECK(fragment_shader.isValid());
            CHECK(pipeline.isValid());
            CHECK(material.isValid());
        }

        TEST_CASE("RenderServer rejects incomplete semantic resource descriptions") {
            RenderServer server;

            CHECK_FALSE(server.createShaderModule(ShaderModuleDesc{}).isValid());
            CHECK_FALSE(server.createGraphicsPipeline(GraphicsPipelineDesc{}).isValid());
            CHECK_FALSE(
                server.createMaterial(MaterialDesc{.pipeline = GraphicsPipelineHandle{.id = 42}}).isValid()
            );
        }

        TEST_CASE("RenderServer rejects graphics pipelines with wrong shader stages") {
            RenderServer server;

            ShaderModuleHandle const fragment_shader = server.createShaderModule(
                ShaderModuleDesc{.stage = shader::ShaderStage::Fragment, .uri = "shader://test.frag.glsl", .source = {}}
            );
            ShaderModuleHandle const vertex_shader = server.createShaderModule(
                ShaderModuleDesc{.stage = shader::ShaderStage::Vertex, .uri = "shader://test.vert.glsl", .source = {}}
            );

            CHECK_FALSE(
                server
                    .createGraphicsPipeline(
                        GraphicsPipelineDesc{
                            .vertex_shader   = fragment_shader,
                            .fragment_shader = vertex_shader,
                        }
                    )
                    .isValid()
            );
        }

    } // namespace
} // namespace delta::grfx::render
