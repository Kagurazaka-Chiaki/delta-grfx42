#ifndef DELTA_GRFX_RENDER_DRAW_DEBUG_TEXTURE_VIEW_DRAW_HPP
#define DELTA_GRFX_RENDER_DRAW_DEBUG_TEXTURE_VIEW_DRAW_HPP

#include "core/result.hpp"
#include "render/core/render_submission.hpp"
#include "render/debug/frame_debug_registry.hpp"
#include "rhi/graphics_pipeline.hpp"
#include "rhi/texture.hpp"

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::render {

    // DebugTextureViewDraw 负责把已解析的 debug texture 画到当前 viewport 的预览区域。
    class DebugTextureViewDraw {
      public:
        ~DebugTextureViewDraw();

        [[nodiscard]] core::Status initialize(asset::AssetServer const &asset_server);
        void                       shutdown();
        void                       draw(ResolvedDebugTextureView const &texture_view, ViewportRect viewport);

      private:
        [[nodiscard]] bool ensurePreviewTexture(rhi::Texture2DView source);

        rhi::GraphicsPipeline pipeline_;
        rhi::Texture2D        preview_texture_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_DRAW_DEBUG_TEXTURE_VIEW_DRAW_HPP
