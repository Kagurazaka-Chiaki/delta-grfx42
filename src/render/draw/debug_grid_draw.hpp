#ifndef DELTA_GRFX_RENDER_DRAW_DEBUG_GRID_DRAW_HPP
#define DELTA_GRFX_RENDER_DRAW_DEBUG_GRID_DRAW_HPP

#include "core/result.hpp"
#include "core/types.hpp"
#include "render/core/debug_options.hpp"
#include "rhi/graphics_pipeline.hpp"

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::render {
    class RenderView;

    // DebugGridDraw 绘制 shader procedural 地面网格；它不拥有 scene state 或 render target。
    class DebugGridDraw {
      public:
        DebugGridDraw()                                 = default;
        DebugGridDraw(DebugGridDraw const &)            = delete;
        DebugGridDraw &operator=(DebugGridDraw const &) = delete;
        DebugGridDraw(DebugGridDraw &&)                 = delete;
        DebugGridDraw &operator=(DebugGridDraw &&)      = delete;
        ~DebugGridDraw();

        [[nodiscard]] core::Status initialize(asset::AssetServer const &asset_server);
        void                       shutdown();
        void                       draw(RenderView const &view, DebugOverlayDepthMode depth_mode);

      private:
        [[nodiscard]] core::Status           createPipelines(asset::AssetServer const &asset_server);
        [[nodiscard]] rhi::GraphicsPipeline &pipelineFor(DebugOverlayDepthMode depth_mode) noexcept;

        rhi::GraphicsPipeline always_visible_pipeline_;
        rhi::GraphicsPipeline depth_tested_pipeline_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_DRAW_DEBUG_GRID_DRAW_HPP
