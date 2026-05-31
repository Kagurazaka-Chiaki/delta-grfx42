#include "render/graph/render_graph.hpp"
#include "render/server/viewport_graph_builder.hpp"

#include <doctest/doctest.h>

#include <array>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] RenderGraphViewportResources testViewportResources() {
            return {
                .color =
                    {
                            .id         = 1,
                            .debug_name = "viewport.main.color",
                            .kind       = RenderGraphResourceKind::Texture2D,
                            .format     = rhi::TextureFormat::R8G8B8A8Srgb,
                            .width      = 64,
                            .height     = 64,
                            .layers     = 1,
                            .mips       = 1,
                            },
                .depth =
                    {
                            .id         = 2,
                            .debug_name = "viewport.main.depth",
                            .kind       = RenderGraphResourceKind::Texture2D,
                            .format     = rhi::TextureFormat::D24Unorm,
                            .width      = 64,
                            .height     = 64,
                            .layers     = 1,
                            .mips       = 1,
                            },
            };
        }

        TEST_CASE("viewport graph builder submits skybox and scene forward") {
            RenderFrameData      frame_data;
            PreparedRenderFrame  prepared_frame;
            FrameDebugRegistry   registry;
            RenderGraph          graph;
            RenderOverlayOptions overlay_options;
            registry.beginFrame(1);

            submitViewportGraph(
                graph,
                {
                    .frame_data                 = frame_data,
                    .overlay_options            = overlay_options,
                    .debug_texture_view_request = nullptr,
                    .prepared_frame             = prepared_frame,
                    .viewport_resources         = testViewportResources(),
                    .viewport                   = {.width = 64, .height = 64},
                    .debug_lines                = {},
                    .debug_registry             = registry,
            }
            );

            CHECK(graph.hasSkyboxSubmission());
            CHECK(graph.hasSceneForwardSubmission());
            CHECK_FALSE(graph.hasDebugOverlaySubmission());
            CHECK_FALSE(graph.hasDebugTextureViewSubmission());
        }

        TEST_CASE("viewport graph builder submits debug overlay for grid") {
            RenderFrameData      frame_data;
            PreparedRenderFrame  prepared_frame;
            FrameDebugRegistry   registry;
            RenderGraph          graph;
            RenderOverlayOptions overlay_options;
            overlay_options.show_ground_grid = true;
            registry.beginFrame(2);

            submitViewportGraph(
                graph,
                {
                    .frame_data                 = frame_data,
                    .overlay_options            = overlay_options,
                    .debug_texture_view_request = nullptr,
                    .prepared_frame             = prepared_frame,
                    .viewport_resources         = testViewportResources(),
                    .viewport                   = {.width = 64, .height = 64},
                    .debug_lines                = {},
                    .debug_registry             = registry,
            }
            );

            CHECK(graph.hasDebugOverlaySubmission());
        }

        TEST_CASE("viewport graph builder submits debug overlay for debug lines") {
            RenderFrameData                    frame_data;
            PreparedRenderFrame                prepared_frame;
            FrameDebugRegistry                 registry;
            RenderGraph                        graph;
            RenderOverlayOptions               overlay_options;
            std::array<DebugLineItem, 1> const debug_lines{};
            registry.beginFrame(3);

            submitViewportGraph(
                graph,
                {
                    .frame_data                 = frame_data,
                    .overlay_options            = overlay_options,
                    .debug_texture_view_request = nullptr,
                    .prepared_frame             = prepared_frame,
                    .viewport_resources         = testViewportResources(),
                    .viewport                   = {.width = 64, .height = 64},
                    .debug_lines                = debug_lines,
                    .debug_registry             = registry,
            }
            );

            CHECK(graph.hasDebugOverlaySubmission());
        }

        TEST_CASE("viewport graph builder submits debug texture view when request resolves") {
            RenderFrameData      frame_data;
            PreparedRenderFrame  prepared_frame;
            FrameDebugRegistry   registry;
            RenderGraph          graph;
            RenderOverlayOptions overlay_options;
            registry.beginFrame(4);
            DebugResourceId const resource_id = registry.registerTextureResource(
                {
                    .name   = "viewport.main.color",
                    .kind   = DebugInspectableResourceKind::Texture2D,
                    .format = rhi::TextureFormat::R8G8B8A8Srgb,
                    .width  = 64,
                    .height = 64,
                    .layers = 1,
                    .mips   = 1,
            },
                {
                    .texture      = {.texture_id = 31, .extent = {.width = 64, .height = 64}},
                    .texture_cube = {},
                }
            );
            DebugTextureViewRequest const request{.resource_id = resource_id};

            submitViewportGraph(
                graph,
                {
                    .frame_data                 = frame_data,
                    .overlay_options            = overlay_options,
                    .debug_texture_view_request = &request,
                    .prepared_frame             = prepared_frame,
                    .viewport_resources         = testViewportResources(),
                    .viewport                   = {.width = 64, .height = 64},
                    .debug_lines                = {},
                    .debug_registry             = registry,
            }
            );

            CHECK(graph.hasDebugTextureViewSubmission());
        }

        TEST_CASE("viewport graph builder skips unresolved debug texture view") {
            RenderFrameData               frame_data;
            PreparedRenderFrame           prepared_frame;
            FrameDebugRegistry            registry;
            RenderGraph                   graph;
            RenderOverlayOptions          overlay_options;
            DebugTextureViewRequest const request{.resource_id = 999};
            registry.beginFrame(5);

            submitViewportGraph(
                graph,
                {
                    .frame_data                 = frame_data,
                    .overlay_options            = overlay_options,
                    .debug_texture_view_request = &request,
                    .prepared_frame             = prepared_frame,
                    .viewport_resources         = testViewportResources(),
                    .viewport                   = {.width = 64, .height = 64},
                    .debug_lines                = {},
                    .debug_registry             = registry,
            }
            );

            CHECK_FALSE(graph.hasDebugTextureViewSubmission());
        }

    } // namespace
} // namespace delta::grfx::render
