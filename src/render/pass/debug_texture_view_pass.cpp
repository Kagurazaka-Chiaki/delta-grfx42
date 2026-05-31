#include "render/pass/debug_texture_view_pass.hpp"

#include "render/draw/debug_texture_view_draw.hpp"

namespace delta::grfx::render {

    void DebugTextureViewPass::execute(DebugTextureViewDraw &draw) {
        if (!has_submission_) {
            return;
        }

        draw.draw(input_.texture_view, input_.viewport);
    }

} // namespace delta::grfx::render
