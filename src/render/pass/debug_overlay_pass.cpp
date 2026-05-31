#include "render/pass/debug_overlay_pass.hpp"

#include "render/draw/debug_grid_draw.hpp"
#include "render/draw/debug_line_draw.hpp"
#include "render/view/render_view.hpp"

namespace delta::grfx::render {

    void DebugOverlayPass::execute(
        RenderView const &view,
        DebugGridDraw    &debug_grid_draw,
        DebugLineDraw    &debug_line_draw
    ) {
        if (!has_submission_) {
            return;
        }

        if (input_.draw_ground_grid) {
            debug_grid_draw.draw(view, input_.ground_grid_depth);
        }
        debug_line_draw.draw(view, input_.debug_lines, input_.line_depth_mode);
    }

} // namespace delta::grfx::render
