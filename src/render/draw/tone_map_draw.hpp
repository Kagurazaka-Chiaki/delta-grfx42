#ifndef DELTA_GRFX_RENDER_DRAW_TONE_MAP_DRAW_HPP
#define DELTA_GRFX_RENDER_DRAW_TONE_MAP_DRAW_HPP

#include "core/result.hpp"
#include "rhi/graphics_pipeline.hpp"
#include "rhi/texture.hpp"
#include "rhi/types.hpp"

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::render {

    // ToneMapDraw 把线性 HDR scene color resolve 到当前绑定的 LDR viewport target。
    class ToneMapDraw {
      public:
        ToneMapDraw()                               = default;
        ToneMapDraw(ToneMapDraw const &)            = delete;
        ToneMapDraw &operator=(ToneMapDraw const &) = delete;
        ToneMapDraw(ToneMapDraw &&)                 = delete;
        ToneMapDraw &operator=(ToneMapDraw &&)      = delete;
        ~ToneMapDraw();

        [[nodiscard]] core::Status initialize(asset::AssetServer const &asset_server);
        void                       shutdown();
        void                       draw(rhi::Texture2DView hdr_scene_color, rhi::Extent2D extent, float exposure_stops);

      private:
        rhi::GraphicsPipeline pipeline_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_DRAW_TONE_MAP_DRAW_HPP
