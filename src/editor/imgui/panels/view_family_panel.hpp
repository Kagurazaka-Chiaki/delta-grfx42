#ifndef DELTA_GRFX_EDITOR_IMGUI_PANELS_VIEW_FAMILY_PANEL_HPP
#define DELTA_GRFX_EDITOR_IMGUI_PANELS_VIEW_FAMILY_PANEL_HPP

namespace delta::grfx::render {
    class ViewFamily;
}

namespace delta::grfx::editor::imgui {

    class ViewFamilyPanel {
      public:
        void draw(render::ViewFamily const &view_family);
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_PANELS_VIEW_FAMILY_PANEL_HPP
