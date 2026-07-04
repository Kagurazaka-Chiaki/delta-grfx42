#ifndef DELTA_GRFX_EDITOR_IMGUI_HOST_IMGUI_EDITOR_LAYER_HPP
#define DELTA_GRFX_EDITOR_IMGUI_HOST_IMGUI_EDITOR_LAYER_HPP

#include "editor/editor_frame_stats.hpp"
#include "editor/editor_layer_config.hpp"
#include "editor/editor_state.hpp"
#include "editor/imgui/host/editor_interaction_controller.hpp"
#include "editor/imgui/host/editor_shell.hpp"
#include "editor/imgui/panels/console_panel.hpp"
#include "editor/imgui/panels/content_panel.hpp"
#include "editor/imgui/panels/debug_panel.hpp"
#include "editor/imgui/panels/hierarchy_panel.hpp"
#include "editor/imgui/panels/inspector_panel.hpp"
#include "editor/imgui/panels/scene_view_panel.hpp"
#include "editor/imgui/panels/view_family_panel.hpp"
#include "editor/viewport/viewport_service.hpp"
#include "input/input_snapshot.hpp"
#include "scene/world.hpp"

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
        EditorState                 state_;
        ViewportService             viewport_service_;
        EditorInteractionController interaction_controller_;
        EditorShell                 shell_;
        SceneViewPanel              scene_view_panel_;
        PreviewPanel                preview_panel_;
        HierarchyPanel              hierarchy_panel_;
        InspectorPanel              inspector_panel_;
        ContentPanel                content_panel_;
        ConsolePanel                console_panel_;
        DebugPanel                  debug_panel_;
        ViewFamilyPanel             view_family_panel_;
        bool                        initialized_ = false;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_HOST_IMGUI_EDITOR_LAYER_HPP
