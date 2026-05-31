#include "render/graph/render_graph.hpp"

#include "render/draw/debug_grid_draw.hpp"
#include "render/draw/debug_line_draw.hpp"
#include "render/draw/debug_texture_view_draw.hpp"
#include "render/draw/skybox_draw.hpp"
#include "render/draw/static_mesh_draw.hpp"
#include "render/view/render_view.hpp"

namespace delta::grfx::render {

    void RenderGraph::execute(
        RenderView const       &view,
        SkyboxDraw             &skybox_draw,
        StaticMeshDraw         &static_mesh_draw,
        StaticMeshDrawResources static_mesh_resources,
        DebugGridDraw          &debug_grid_draw,
        DebugLineDraw          &debug_line_draw,
        DebugTextureViewDraw   &debug_texture_view_draw
    ) {
        skybox_pass_.execute(view, skybox_draw);
        scene_forward_pass_.execute(view, static_mesh_draw, static_mesh_resources);
        debug_overlay_pass_.execute(view, debug_grid_draw, debug_line_draw);
        debug_texture_view_pass_.execute(debug_texture_view_draw);
    }

} // namespace delta::grfx::render
