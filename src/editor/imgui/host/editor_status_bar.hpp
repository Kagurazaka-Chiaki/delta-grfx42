#ifndef DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_STATUS_BAR_HPP
#define DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_STATUS_BAR_HPP

#include "editor/editor_frame_stats.hpp"

namespace delta::grfx::editor::imgui {

    class EditorStatusBar {
      public:
        [[nodiscard]] static float height();

        void draw(EditorFrameStats const &stats, int viewport_width, int viewport_height);
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_STATUS_BAR_HPP
