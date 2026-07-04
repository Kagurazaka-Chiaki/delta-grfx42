#ifndef DELTA_GRFX_EDITOR_VIEWPORT_VIEWPORT_CONTEXT_HPP
#define DELTA_GRFX_EDITOR_VIEWPORT_VIEWPORT_CONTEXT_HPP

#include "editor/viewport/camera_controller.hpp"
#include "editor/viewport/scene_view_panel_state.hpp"
#include "render/core/render_submission.hpp"

#include <vector>

namespace delta::grfx::editor::viewport {

    struct ViewportContext {
        std::vector<SceneViewPanelState>           panel_states;
        std::vector<render::RenderViewportRequest> requests;
        std::vector<CameraController>              camera_controllers;
    };

} // namespace delta::grfx::editor::viewport

#endif // DELTA_GRFX_EDITOR_VIEWPORT_VIEWPORT_CONTEXT_HPP
