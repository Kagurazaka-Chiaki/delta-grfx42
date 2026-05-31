#include "render/graph/render_graph.hpp"
#include "render/pass/debug_overlay_pass.hpp"
#include "render/pass/debug_texture_view_pass.hpp"
#include "render/pass/scene_forward_pass.hpp"

#include <doctest/doctest.h>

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

        TEST_CASE("SceneForwardPass reset clears submission state") {
            SceneForwardPass pass;

            pass.submit(SceneForwardPassInput{});
            CHECK(pass.hasSubmission());

            pass.reset();

            CHECK_FALSE(pass.hasSubmission());
        }

        TEST_CASE("SceneForwardPass tracks submitted empty input") {
            SceneForwardPass pass;

            CHECK_FALSE(pass.hasSubmission());

            pass.submit(SceneForwardPassInput{});

            CHECK(pass.hasSubmission());
        }

        TEST_CASE("SkyboxPass reset clears submission state") {
            SkyboxPass pass;

            pass.submit(SkyboxPassInput{});
            CHECK(pass.hasSubmission());

            pass.reset();

            CHECK_FALSE(pass.hasSubmission());
        }

        TEST_CASE("SkyboxPass declares viewport color write and depth read") {
            SkyboxPass pass;

            SkyboxPassInput input{};
            input.viewport_resources = testViewportResources();
            pass.submit(input);

            std::span<RenderGraphResourceUsage const> const usages = pass.resourceUsages();
            CHECK(usages.size() == 2U);
            if (usages.size() != 2U) {
                return;
            }
            CHECK(usages[0].resource.debug_name == "viewport.main.color");
            CHECK(usages[0].access == RenderGraphResourceAccess::Write);
            CHECK(usages[1].resource.debug_name == "viewport.main.depth");
            CHECK(usages[1].access == RenderGraphResourceAccess::Read);
        }

        TEST_CASE("RenderGraph reset clears skybox submission state") {
            RenderGraph graph;

            graph.submitSkybox(SkyboxPassInput{});
            CHECK(graph.hasSkyboxSubmission());

            graph.reset();

            CHECK_FALSE(graph.hasSkyboxSubmission());
        }

        TEST_CASE("RenderGraph exposes skybox resource usages") {
            RenderGraph graph;

            SkyboxPassInput input{};
            input.viewport_resources = testViewportResources();
            graph.submitSkybox(input);

            std::span<RenderGraphResourceUsage const> const usages = graph.skyboxResourceUsages();
            CHECK(usages.size() == 2U);
            if (usages.size() != 2U) {
                return;
            }
            CHECK(usages[0].access == RenderGraphResourceAccess::Write);
            CHECK(usages[1].access == RenderGraphResourceAccess::Read);
        }

        TEST_CASE("SceneForwardPass declares viewport color and depth writes") {
            SceneForwardPass pass;

            SceneForwardPassInput input{};
            input.viewport_resources = testViewportResources();
            pass.submit(input);

            std::span<RenderGraphResourceUsage const> const usages = pass.resourceUsages();
            CHECK(usages.size() == 2U);
            if (usages.size() != 2U) {
                return;
            }
            CHECK(usages[0].resource.debug_name == "viewport.main.color");
            CHECK(usages[0].access == RenderGraphResourceAccess::Write);
            CHECK(usages[1].resource.debug_name == "viewport.main.depth");
            CHECK(usages[1].access == RenderGraphResourceAccess::Write);
        }

        TEST_CASE("RenderGraph reset clears scene forward submission state") {
            RenderGraph graph;

            graph.submitSceneForward(SceneForwardPassInput{});
            CHECK(graph.hasSceneForwardSubmission());

            graph.reset();

            CHECK_FALSE(graph.hasSceneForwardSubmission());
        }

        TEST_CASE("RenderGraph exposes scene forward resource usages") {
            RenderGraph graph;

            SceneForwardPassInput input{};
            input.viewport_resources = testViewportResources();
            graph.submitSceneForward(input);

            std::span<RenderGraphResourceUsage const> const usages = graph.sceneForwardResourceUsages();
            CHECK(usages.size() == 2U);
            if (usages.size() != 2U) {
                return;
            }
            CHECK(usages[0].access == RenderGraphResourceAccess::Write);
            CHECK(usages[1].access == RenderGraphResourceAccess::Write);
        }

        TEST_CASE("DebugOverlayPass reset clears submission state") {
            DebugOverlayPass pass;

            pass.submit(DebugOverlayPassInput{});
            CHECK(pass.hasSubmission());

            pass.reset();

            CHECK_FALSE(pass.hasSubmission());
        }

        TEST_CASE("DebugOverlayPass tracks submitted empty input") {
            DebugOverlayPass pass;

            CHECK_FALSE(pass.hasSubmission());

            pass.submit(DebugOverlayPassInput{});

            CHECK(pass.hasSubmission());
        }

        TEST_CASE("DebugOverlayPass tracks submitted grid input") {
            DebugOverlayPass pass;

            DebugOverlayPassInput input{};
            input.line_depth_mode   = DebugOverlayDepthMode::AlwaysVisible;
            input.draw_ground_grid  = true;
            input.ground_grid_depth = DebugOverlayDepthMode::DepthTested;
            pass.submit(input);

            CHECK(pass.hasSubmission());
        }

        TEST_CASE("DebugOverlayPass declares viewport color and depth read writes") {
            DebugOverlayPass pass;

            DebugOverlayPassInput input{};
            input.draw_ground_grid   = true;
            input.viewport_resources = testViewportResources();
            pass.submit(input);

            std::span<RenderGraphResourceUsage const> const usages = pass.resourceUsages();
            CHECK(usages.size() == 2U);
            if (usages.size() != 2U) {
                return;
            }
            CHECK(usages[0].resource.debug_name == "viewport.main.color");
            CHECK(usages[0].access == RenderGraphResourceAccess::ReadWrite);
            CHECK(usages[1].resource.debug_name == "viewport.main.depth");
            CHECK(usages[1].access == RenderGraphResourceAccess::ReadWrite);
        }

        TEST_CASE("RenderGraph reset clears debug overlay submission state") {
            RenderGraph graph;

            graph.submitDebugOverlay(DebugOverlayPassInput{});
            CHECK(graph.hasDebugOverlaySubmission());

            graph.reset();

            CHECK_FALSE(graph.hasDebugOverlaySubmission());
        }

        TEST_CASE("RenderGraph exposes debug overlay resource usages") {
            RenderGraph graph;

            DebugOverlayPassInput input{};
            input.viewport_resources = testViewportResources();
            graph.submitDebugOverlay(input);

            std::span<RenderGraphResourceUsage const> const usages = graph.debugOverlayResourceUsages();
            CHECK(usages.size() == 2U);
            if (usages.size() != 2U) {
                return;
            }
            CHECK(usages[0].access == RenderGraphResourceAccess::ReadWrite);
            CHECK(usages[1].access == RenderGraphResourceAccess::ReadWrite);
        }

        TEST_CASE("DebugTextureViewPass reset clears submission state") {
            DebugTextureViewPass pass;

            pass.submit(DebugTextureViewPassInput{});
            CHECK(pass.hasSubmission());

            pass.reset();

            CHECK_FALSE(pass.hasSubmission());
        }

        TEST_CASE("DebugTextureViewPass tracks submitted resolved texture") {
            DebugTextureViewPass pass;

            CHECK_FALSE(pass.hasSubmission());

            ResolvedDebugTextureView const texture_view{
                .desc =
                    {
                           .id     = 3,
                           .name   = "viewport.main.color",
                           .kind   = DebugInspectableResourceKind::Texture2D,
                           .format = rhi::TextureFormat::R8G8B8A8Srgb,
                           .width  = 64,
                           .height = 64,
                           .layers = 1,
                           .mips   = 1,
                           },
                .resource =
                    {
                           .texture      = {.texture_id = 13, .extent = {.width = 64, .height = 64}},
                           .texture_cube = {},
                           },
                .mode = DebugTextureViewMode::Rgb,
            };

            DebugTextureViewPassInput input{};
            input.texture_view = texture_view;
            input.viewport     = {.width = 64, .height = 64};
            pass.submit(input);

            CHECK(pass.hasSubmission());
        }

        TEST_CASE("DebugTextureViewPass declares selected resource read and viewport color write") {
            DebugTextureViewPass      pass;
            RenderGraphResource const selected_resource{
                .id         = 3,
                .debug_name = "ibl.background_cubemap",
                .kind       = RenderGraphResourceKind::TextureCube,
                .format     = rhi::TextureFormat::R8G8B8A8Srgb,
                .width      = 128,
                .height     = 128,
                .layers     = 6,
                .mips       = 1,
            };

            DebugTextureViewPassInput input{};
            input.selected_resource  = selected_resource;
            input.viewport_resources = testViewportResources();
            pass.submit(input);

            std::span<RenderGraphResourceUsage const> const usages = pass.resourceUsages();
            CHECK(usages.size() == 2U);
            if (usages.size() != 2U) {
                return;
            }
            CHECK(usages[0].resource.debug_name == "ibl.background_cubemap");
            CHECK(usages[0].access == RenderGraphResourceAccess::Read);
            CHECK(usages[1].resource.debug_name == "viewport.main.color");
            CHECK(usages[1].access == RenderGraphResourceAccess::Write);
        }

        TEST_CASE("RenderGraph reset clears debug texture view submission state") {
            RenderGraph graph;

            graph.submitDebugTextureView(DebugTextureViewPassInput{});
            CHECK(graph.hasDebugTextureViewSubmission());

            graph.reset();

            CHECK_FALSE(graph.hasDebugTextureViewSubmission());
        }

        TEST_CASE("RenderGraph exposes debug texture view resource usages") {
            RenderGraph               graph;
            RenderGraphResource const selected_resource{
                .id         = 3,
                .debug_name = "viewport.main.depth",
                .kind       = RenderGraphResourceKind::Texture2D,
                .format     = rhi::TextureFormat::D24Unorm,
                .width      = 64,
                .height     = 64,
                .layers     = 1,
                .mips       = 1,
            };

            DebugTextureViewPassInput input{};
            input.selected_resource  = selected_resource;
            input.viewport_resources = testViewportResources();
            graph.submitDebugTextureView(input);

            std::span<RenderGraphResourceUsage const> const usages = graph.debugTextureViewResourceUsages();
            CHECK(usages.size() == 2U);
            if (usages.size() != 2U) {
                return;
            }
            CHECK(usages[0].access == RenderGraphResourceAccess::Read);
            CHECK(usages[1].access == RenderGraphResourceAccess::Write);
        }

    } // namespace
} // namespace delta::grfx::render
