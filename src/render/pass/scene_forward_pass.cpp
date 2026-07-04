#include "render/pass/scene_forward_pass.hpp"

#include "render/draw/static_mesh_draw.hpp"
#include "render/view/render_view.hpp"

namespace delta::grfx::render {

    void SceneForwardPass::execute(
        RenderView const       &view,
        StaticMeshDraw         &static_mesh_draw,
        StaticMeshDrawResources static_mesh_resources
    ) {
        if (!has_submission_) {
            return;
        }

        static_mesh_draw.draw(
            view,
            input_.static_meshes,
            input_.directional_lights,
            input_.point_lights,
            input_.environment,
            input_.prepared_ibl,
            static_mesh_resources
        );
    }

} // namespace delta::grfx::render
