#ifndef DELTA_GRFX_EDITOR_IMGUI_IMGUI_EDITOR_LAYER_HPP
#define DELTA_GRFX_EDITOR_IMGUI_IMGUI_EDITOR_LAYER_HPP

#include "editor/editor_command_host.hpp"
#include "editor/editor_frame_stats.hpp"
#include "editor/editor_layer_config.hpp"
#include "editor/editor_selection.hpp"
#include "editor/imgui/console_panel.hpp"
#include "editor/imgui/content_panel.hpp"
#include "editor/imgui/debug_panel.hpp"
#include "editor/imgui/editor_dockspace.hpp"
#include "editor/imgui/editor_shortcuts.hpp"
#include "editor/imgui/editor_status_bar.hpp"
#include "editor/imgui/hierarchy_panel.hpp"
#include "editor/imgui/inspector_panel.hpp"
#include "editor/imgui/view_family_panel.hpp"
#include "editor/imgui/viewport_panel.hpp"
#include "editor/viewport/viewport_service.hpp"
#include "input/input_snapshot.hpp"
#include "scene/world.hpp"

#include <string_view>

namespace delta::grfx {

    class AssetSubsystem;
    class Window;

    namespace render {
        class RenderServer;
    }

} // namespace delta::grfx

namespace delta::grfx::editor::imgui {

    class ImGuiEditorLayer {
      public:
        explicit ImGuiEditorLayer(EditorLayerConfig config = {});
        ImGuiEditorLayer(ImGuiEditorLayer const &)            = delete;
        ImGuiEditorLayer &operator=(ImGuiEditorLayer const &) = delete;
        ImGuiEditorLayer(ImGuiEditorLayer &&)                 = delete;
        ImGuiEditorLayer &operator=(ImGuiEditorLayer &&)      = delete;
        ~ImGuiEditorLayer();

        bool initialize(scene::World const &world);
        void shutdown();
        void draw(
            scene::World               &world,
            AssetSubsystem             &asset,
            render::RenderServer       &render,
            Window                     &window,
            input::InputSnapshot const &input,
            EditorFrameStats const     &stats
        );

      private:
        static void drawMainMenuBarCallback(void *user_data);

        void handleKeyboardShortcuts(scene::World &world, input::InputSnapshot const &input);
        void executeCommandAction(std::string_view action_id, scene::World &world);
        void applyCommandChanges(command::CommandChangeFlags flags, scene::World &world);

        void drawDockspace();
        void drawMainMenuBar();
        void drawOptionalDebugWindows();
        void resetCamera(scene::World &world, scene::EntityId camera_entity);
        void validateSelection(scene::World const &world);

        EditorLayerConfig config_;
        EditorSelection   selection_;
        EditorCommandHost command_host_;
        ViewportService   viewport_service_;
        EditorDockspace   dockspace_;
        EditorStatusBar   status_bar_;
        ViewportPanel     viewport_panel_;
        ViewportPanel     preview_panel_;
        HierarchyPanel    hierarchy_panel_;
        InspectorPanel    inspector_panel_;
        ContentPanel      content_panel_;
        ConsolePanel      console_panel_;
        DebugPanel        debug_panel_;
        ViewFamilyPanel   view_family_panel_;
        scene::World     *active_world_           = nullptr;
        bool              render_debug_applied_   = false;
        bool              render_overlay_applied_ = false;
        bool              initialized_            = false;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_IMGUI_EDITOR_LAYER_HPP
