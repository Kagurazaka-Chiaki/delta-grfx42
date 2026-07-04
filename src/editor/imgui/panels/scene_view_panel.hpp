#ifndef DELTA_GRFX_EDITOR_IMGUI_PANELS_SCENE_VIEW_PANEL_HPP
#define DELTA_GRFX_EDITOR_IMGUI_PANELS_SCENE_VIEW_PANEL_HPP

#include "editor/imgui/widgets/viewport_header.hpp"
#include "editor/viewport/scene_view_panel_state.hpp"
#include "editor/viewport/viewport_options.hpp"

namespace delta::grfx {

    namespace render {
        class RenderServer;
    }

} // namespace delta::grfx

namespace delta::grfx::editor::imgui {

    struct SceneViewPanelConfig {
        char const *window_name          = viewport::kSceneViewWindowName;
        char const *viewport_name        = viewport::kSceneViewTargetName;
        bool        camera_input_enabled = true;
        bool        reset_camera_enabled = true;
    };

    class SceneViewPanel {
      public:
        explicit SceneViewPanel(SceneViewPanelConfig config = {});

        [[nodiscard]] viewport::SceneViewPanelState draw(render::RenderServer &render);

        [[nodiscard]] int width() const;
        [[nodiscard]] int height() const;

      private:
        [[nodiscard]] bool drawHeader();

        SceneViewPanelConfig             config_;
        ViewportHeader                   viewport_header_;
        viewport::ViewportAspectMode     aspect_mode_     = viewport::ViewportAspectMode::Free;
        viewport::ViewportResolutionMode resolution_mode_ = viewport::ViewportResolutionMode::Free;
        viewport::ViewportCameraRigMode  camera_rig_mode_ = viewport::ViewportCameraRigMode::Orbit;
        int                              viewport_width_  = 0;
        int                              viewport_height_ = 0;
    };

    class PreviewPanel {
      public:
        [[nodiscard]] viewport::SceneViewPanelState draw(render::RenderServer &render);

      private:
        int preview_width_  = 0;
        int preview_height_ = 0;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_PANELS_SCENE_VIEW_PANEL_HPP
