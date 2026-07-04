#ifndef DELTA_GRFX_EDITOR_VIEWPORT_SCENE_VIEW_PANEL_STATE_HPP
#define DELTA_GRFX_EDITOR_VIEWPORT_SCENE_VIEW_PANEL_STATE_HPP

#include "editor/viewport/viewport_options.hpp"

#include <string>

namespace delta::grfx::editor::viewport {

    inline constexpr char kSceneViewWindowName[] = "Scene View";
    inline constexpr char kSceneViewTargetName[] = "Viewport";
    inline constexpr char kPreviewTargetName[]   = "Preview";

    struct SceneViewPanelState {
        std::string           viewport_name;
        int                   render_width            = 0;
        int                   render_height           = 0;
        int                   display_width           = 0;
        int                   display_height          = 0;
        float                 image_min_x             = 0.0F;
        float                 image_min_y             = 0.0F;
        float                 image_max_x             = 0.0F;
        float                 image_max_y             = 0.0F;
        bool                  render_target_available = false;
        bool                  image_hovered           = false;
        bool                  camera_input_enabled    = false;
        bool                  reset_camera_requested  = false;
        ViewportCameraRigMode camera_rig_mode         = ViewportCameraRigMode::Orbit;
    };

} // namespace delta::grfx::editor::viewport

#endif // DELTA_GRFX_EDITOR_VIEWPORT_SCENE_VIEW_PANEL_STATE_HPP
