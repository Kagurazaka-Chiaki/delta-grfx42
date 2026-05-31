#ifndef DELTA_GRFX_RENDER_DRAW_DEBUG_LINE_DRAW_HPP
#define DELTA_GRFX_RENDER_DRAW_DEBUG_LINE_DRAW_HPP

#include "core/result.hpp"
#include "core/types.hpp"
#include "math/vector.hpp"
#include "render/core/debug_options.hpp"
#include "render/debug/line.hpp"
#include "rhi/dynamic_vertex_buffer.hpp"
#include "rhi/graphics_pipeline.hpp"

#include <span>
#include <vector>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::render {
    class RenderView;

    // DebugLineDraw 是 debug overlay 的 line 提交器；不表达 scene component 或 gizmo 交互。
    class DebugLineDraw {
      public:
        DebugLineDraw()                                 = default;
        DebugLineDraw(DebugLineDraw const &)            = delete;
        DebugLineDraw &operator=(DebugLineDraw const &) = delete;
        DebugLineDraw(DebugLineDraw &&)                 = delete;
        DebugLineDraw &operator=(DebugLineDraw &&)      = delete;
        ~DebugLineDraw();

        [[nodiscard]] core::Status initialize(asset::AssetServer const &asset_server);
        void                       shutdown();
        void                       draw(
            RenderView const              &view,
            std::span<DebugLineItem const> lines,
            DebugOverlayDepthMode          depth_mode
        );

      private:
        struct DebugLineVertex {
            math::Vec3 position;
            math::Vec4 color;
        };

        [[nodiscard]] core::Status           createPipelines(asset::AssetServer const &asset_server);
        [[nodiscard]] core::Status           createVertexBuffer();
        [[nodiscard]] rhi::GraphicsPipeline &pipelineFor(DebugOverlayDepthMode depth_mode) noexcept;

        rhi::GraphicsPipeline        always_visible_pipeline_;
        rhi::GraphicsPipeline        depth_tested_pipeline_;
        rhi::DynamicVertexBuffer     vertex_buffer_;
        std::vector<DebugLineVertex> vertices_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_DRAW_DEBUG_LINE_DRAW_HPP
