#ifndef DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_DOCKSPACE_HPP
#define DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_DOCKSPACE_HPP

namespace delta::grfx::editor::imgui {

    struct EditorDockspaceDesc {
        char const *window_name            = "Editor";
        char const *dockspace_id_name      = "EditorDockSpace";
        float       reserved_bottom_height = 0.0F;
        void (*draw_menu_bar)(void *)      = nullptr;
        void *user_data                    = nullptr;
    };

    class EditorDockspace {
      public:
        void requestResetLayout();
        void draw(EditorDockspaceDesc const &desc);

      private:
        bool reset_layout_requested_ = false;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_DOCKSPACE_HPP
