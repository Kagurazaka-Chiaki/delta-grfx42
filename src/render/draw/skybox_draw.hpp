#ifndef DELTA_GRFX_RENDER_DRAW_SKYBOX_DRAW_HPP
#define DELTA_GRFX_RENDER_DRAW_SKYBOX_DRAW_HPP

#include "core/result.hpp"
#include "rhi/graphics_pipeline.hpp"
#include "rhi/mesh_buffer.hpp"

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::render {
    struct PreparedIblEnvironment;
    class RenderView;

    // SkyboxDraw 只负责绘制 render side 已准备好的背景 cubemap。
    class SkyboxDraw {
      public:
        SkyboxDraw()                              = default;
        SkyboxDraw(SkyboxDraw const &)            = delete;
        SkyboxDraw &operator=(SkyboxDraw const &) = delete;
        SkyboxDraw(SkyboxDraw &&)                 = delete;
        SkyboxDraw &operator=(SkyboxDraw &&)      = delete;
        ~SkyboxDraw();

        [[nodiscard]] core::Status initialize(asset::AssetServer const &asset_server);
        void                       shutdown();
        void                       draw(RenderView const &view, PreparedIblEnvironment const &environment);

      private:
        [[nodiscard]] core::Status createPipeline(asset::AssetServer const &asset_server);
        [[nodiscard]] core::Status createCubeMesh();

        rhi::GraphicsPipeline pipeline_;
        rhi::MeshBuffer       cube_mesh_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_DRAW_SKYBOX_DRAW_HPP
