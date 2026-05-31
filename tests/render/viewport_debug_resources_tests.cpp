#include "render/server/viewport_debug_resources.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::render {
    namespace {

        TEST_CASE("viewport debug resources register main color and depth metadata") {
            FrameDebugRegistry registry;
            registry.beginFrame(9);

            RegisteredViewportDebugResources const result = registerViewportDebugResources(
                registry,
                {
                    .viewport_name = "",
                    .target_size   = {.width = 320,                                  .height = 200                                                       },
                    .color_texture = {.texture_id = 11,                         .extent = {.width = 320, .height = 200}},
                    .depth_texture =
                        {
                                      .texture_id = 12,
                                      .extent     = {.width = 320, .height = 200},                                      .format     = rhi::TextureFormat::D24Unorm,
                                      },
            }
            );

            CHECK(result.color_resource_id == 1);
            CHECK(result.depth_resource_id == 2);
            CHECK(result.color_resource_name == "viewport.main.color");
            CHECK(result.depth_resource_name == "viewport.main.depth");
            CHECK(result.viewport_resources.color.debug_name == "viewport.main.color");
            CHECK(result.viewport_resources.color.format == rhi::TextureFormat::R8G8B8A8Srgb);
            CHECK(result.viewport_resources.color.width == 320);
            CHECK(result.viewport_resources.depth.debug_name == "viewport.main.depth");
            CHECK(result.viewport_resources.depth.format == rhi::TextureFormat::D24Unorm);
            CHECK(result.viewport_resources.depth.height == 200);

            FrameDebugSnapshot const snapshot = registry.snapshot();
            CHECK(snapshot.resources.size() == 2U);
            if (snapshot.resources.size() != 2U) {
                return;
            }
            CHECK(snapshot.resources[0].name == "viewport.main.color");
            CHECK(snapshot.resources[1].name == "viewport.main.depth");
        }

        TEST_CASE("viewport debug resources preserve named viewport") {
            FrameDebugRegistry registry;
            registry.beginFrame(10);

            RegisteredViewportDebugResources const result = registerViewportDebugResources(
                registry,
                {
                    .viewport_name = "scene",
                    .target_size   = {.width = 64,                                 .height = 64                                                       },
                    .color_texture = {.texture_id = 21,                         .extent = {.width = 64, .height = 64}},
                    .depth_texture =
                        {
                                      .texture_id = 22,
                                      .extent     = {.width = 64, .height = 64},                                      .format     = rhi::TextureFormat::D24Unorm,
                                      },
            }
            );

            CHECK(result.color_resource_name == "viewport.scene.color");
            CHECK(result.depth_resource_name == "viewport.scene.depth");
            CHECK(result.viewport_resources.color.id == result.color_resource_id);
            CHECK(result.viewport_resources.depth.id == result.depth_resource_id);
        }

    } // namespace
} // namespace delta::grfx::render
