#ifndef DELTA_GRFX_EDITOR_IMGUI_PANELS_DEBUG_PANEL_HPP
#define DELTA_GRFX_EDITOR_IMGUI_PANELS_DEBUG_PANEL_HPP

#include "render/core/debug_options.hpp"
#include "render/debug/debug_texture_view_request.hpp"
#include "render/debug/frame_debug_snapshot.hpp"

#include <optional>

namespace delta::grfx::editor::imgui {

    struct DebugPanelReport {
        bool changed = false;
    };

    class DebugPanel {
      public:
        [[nodiscard]] DebugPanelReport draw(
            render::RenderDebugOptions                     &debug_options,
            render::RenderOverlayOptions                   &overlay_options,
            render::FrameDebugSnapshot const               &frame_debug_snapshot,
            std::optional<render::DebugTextureViewRequest> &debug_texture_view_request
        );

      private:
        std::optional<render::DebugResourceId> selected_debug_resource_id_;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_PANELS_DEBUG_PANEL_HPP
