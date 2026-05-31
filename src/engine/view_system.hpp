#ifndef DELTA_GRFX_ENGINE_VIEW_SYSTEM_HPP
#define DELTA_GRFX_ENGINE_VIEW_SYSTEM_HPP

#include "render/view/view_builder.hpp"

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::engine {

    // ViewSystem 是从 World 构造 render view 输入的有界处理步骤。
    // 它不拥有生命周期，也不应保存长期 editor、scene 或 render 后端状态。
    class ViewSystem {
      public:
        [[nodiscard]] render::ViewBuildDesc buildMainView(scene::World const &world, render::ViewportRect viewport) const noexcept;
    };

} // namespace delta::grfx::engine

#endif // DELTA_GRFX_ENGINE_VIEW_SYSTEM_HPP
