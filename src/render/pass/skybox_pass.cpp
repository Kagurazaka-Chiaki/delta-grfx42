#include "render/pass/skybox_pass.hpp"

#include "render/draw/skybox_draw.hpp"

namespace delta::grfx::render {

    void SkyboxPass::execute(RenderView const &view, SkyboxDraw &skybox_draw) {
        if (!has_submission_) {
            return;
        }

        skybox_draw.draw(view, input_.prepared_ibl);
    }

} // namespace delta::grfx::render
