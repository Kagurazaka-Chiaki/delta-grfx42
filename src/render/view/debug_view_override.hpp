#ifndef DELTA_GRFX_RENDER_VIEW_DEBUG_VIEW_OVERRIDE_HPP
#define DELTA_GRFX_RENDER_VIEW_DEBUG_VIEW_OVERRIDE_HPP

#include "render/core/debug_options.hpp"
#include "render/core/render_submission.hpp"
#include "render/view/render_view.hpp"

namespace delta::grfx::render {

    [[nodiscard]] RenderView applyDebugViewOverride(
        RenderView const  &view,
        ViewportRect       viewport,
        RenderDebugOptions debug_options
    ) noexcept;

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_VIEW_DEBUG_VIEW_OVERRIDE_HPP
