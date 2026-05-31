#ifndef DELTA_GRFX_RENDER_VIEW_EXTRACTION_HPP
#define DELTA_GRFX_RENDER_VIEW_EXTRACTION_HPP

#include "render/view/view_builder.hpp"

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::render {

    // 从 scene World 抽取当前主视图的 render view 输入。
    // 这是 scene -> render 的 extraction 边界，不属于 render/core。
    [[nodiscard]] ViewBuildDesc buildMainRenderViewDesc(scene::World const &world, ViewportRect viewport) noexcept;

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_VIEW_EXTRACTION_HPP
