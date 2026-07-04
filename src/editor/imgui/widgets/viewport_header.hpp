#ifndef DELTA_GRFX_EDITOR_IMGUI_WIDGETS_VIEWPORT_HEADER_HPP
#define DELTA_GRFX_EDITOR_IMGUI_WIDGETS_VIEWPORT_HEADER_HPP

#include "editor/viewport/viewport_options.hpp"

namespace delta::grfx::editor::imgui {

    struct ViewportHeaderDesc {
        viewport::ViewportAspectMode     *aspect_mode          = nullptr;
        viewport::ViewportResolutionMode *resolution_mode      = nullptr;
        viewport::ViewportCameraRigMode  *camera_rig_mode      = nullptr;
        int                               render_target_width  = 0;
        int                               render_target_height = 0;
        bool                              reset_camera_enabled = true;
    };

    struct ViewportHeaderReport {
        bool reset_camera_requested = false;
    };

    class ViewportHeader {
      public:
        [[nodiscard]] ViewportHeaderReport draw(ViewportHeaderDesc desc);
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_WIDGETS_VIEWPORT_HEADER_HPP
