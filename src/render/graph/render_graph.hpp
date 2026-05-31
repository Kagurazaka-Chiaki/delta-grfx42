#ifndef DELTA_GRFX_RENDER_GRAPH_RENDER_GRAPH_HPP
#define DELTA_GRFX_RENDER_GRAPH_RENDER_GRAPH_HPP

#include "render/pass/debug_overlay_pass.hpp"
#include "render/pass/debug_texture_view_pass.hpp"
#include "render/pass/scene_forward_pass.hpp"
#include "render/pass/skybox_pass.hpp"

#include <span>

namespace delta::grfx::render {
    class DebugGridDraw;
    class DebugLineDraw;
    class DebugTextureViewDraw;
    class RenderView;
    class SkyboxDraw;
    class StaticMeshDraw;
    struct StaticMeshDrawResources;

    // RenderGraph 目前只是固定顺序的 pass 调度占位，不拥有 frame data 或 render target。
    class RenderGraph {
      public:
        void reset() noexcept {
            skybox_pass_.reset();
            scene_forward_pass_.reset();
            debug_overlay_pass_.reset();
            debug_texture_view_pass_.reset();
        }

        void submitSkybox(SkyboxPassInput input) noexcept {
            skybox_pass_.submit(input);
        }

        void submitSceneForward(SceneForwardPassInput input) noexcept {
            scene_forward_pass_.submit(input);
        }

        void submitDebugOverlay(DebugOverlayPassInput input) noexcept {
            debug_overlay_pass_.submit(input);
        }

        void submitDebugTextureView(DebugTextureViewPassInput input) noexcept {
            debug_texture_view_pass_.submit(input);
        }

        void execute(
            RenderView const       &view,
            SkyboxDraw             &skybox_draw,
            StaticMeshDraw         &static_mesh_draw,
            StaticMeshDrawResources static_mesh_resources,
            DebugGridDraw          &debug_grid_draw,
            DebugLineDraw          &debug_line_draw,
            DebugTextureViewDraw   &debug_texture_view_draw
        );

        [[nodiscard]] bool hasSceneForwardSubmission() const noexcept {
            return scene_forward_pass_.hasSubmission();
        }

        [[nodiscard]] bool hasSkyboxSubmission() const noexcept {
            return skybox_pass_.hasSubmission();
        }

        [[nodiscard]] bool hasDebugOverlaySubmission() const noexcept {
            return debug_overlay_pass_.hasSubmission();
        }

        [[nodiscard]] bool hasDebugTextureViewSubmission() const noexcept {
            return debug_texture_view_pass_.hasSubmission();
        }

        [[nodiscard]] std::span<RenderGraphResourceUsage const> sceneForwardResourceUsages() const noexcept {
            return scene_forward_pass_.resourceUsages();
        }

        [[nodiscard]] std::span<RenderGraphResourceUsage const> skyboxResourceUsages() const noexcept {
            return skybox_pass_.resourceUsages();
        }

        [[nodiscard]] std::span<RenderGraphResourceUsage const> debugOverlayResourceUsages() const noexcept {
            return debug_overlay_pass_.resourceUsages();
        }

        [[nodiscard]] std::span<RenderGraphResourceUsage const> debugTextureViewResourceUsages() const noexcept {
            return debug_texture_view_pass_.resourceUsages();
        }

      private:
        SkyboxPass           skybox_pass_;
        SceneForwardPass     scene_forward_pass_;
        DebugOverlayPass     debug_overlay_pass_;
        DebugTextureViewPass debug_texture_view_pass_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_GRAPH_RENDER_GRAPH_HPP
