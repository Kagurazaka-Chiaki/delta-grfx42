#ifndef DELTA_GRFX_EDITOR_IMGUI_VIEWPORT_PANEL_HPP
#define DELTA_GRFX_EDITOR_IMGUI_VIEWPORT_PANEL_HPP

#include "editor/imgui/widgets/viewport_header.hpp"
#include "editor/viewport/viewport_options.hpp"
#include "editor/viewport/viewport_panel.hpp"

namespace delta::grfx {

    namespace render {
        class RenderServer;
    }
} // namespace delta::grfx

namespace delta::grfx::editor::imgui {

    struct ViewportPanelConfig {
        char const *window_name          = "Viewport";
        bool        camera_input_enabled = true;
        bool        reset_camera_enabled = true;
    };

    class ViewportPanel {
      public:
        explicit ViewportPanel(ViewportPanelConfig config = {});

        [[nodiscard]] viewport::ViewportPanelState draw(render::RenderServer &render);

        [[nodiscard]] int width() const;
        [[nodiscard]] int height() const;

      private:
        [[nodiscard]] bool drawHeader();

        ViewportPanelConfig              config_;
        ViewportHeader                   viewport_header_;
        viewport::ViewportAspectMode     aspect_mode_     = viewport::ViewportAspectMode::Free;
        viewport::ViewportResolutionMode resolution_mode_ = viewport::ViewportResolutionMode::Free;
        viewport::ViewportCameraRigMode  camera_rig_mode_ = viewport::ViewportCameraRigMode::Orbit;
        int                              viewport_width_  = 0;
        int                              viewport_height_ = 0;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_VIEWPORT_PANEL_HPP
