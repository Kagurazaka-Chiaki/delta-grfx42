#include "engine/view_system.hpp"

#include "render/extract/view_extraction.hpp"

namespace delta::grfx::engine {

    render::ViewBuildDesc ViewSystem::buildMainView(scene::World const &world, render::ViewportRect viewport) const noexcept {
        return render::buildMainRenderViewDesc(world, viewport);
    }

} // namespace delta::grfx::engine
