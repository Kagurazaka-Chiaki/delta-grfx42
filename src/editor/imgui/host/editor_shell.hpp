#ifndef DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_SHELL_HPP
#define DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_SHELL_HPP

#include "editor/editor_frame_stats.hpp"
#include "editor/imgui/host/editor_dockspace.hpp"
#include "editor/imgui/host/editor_status_bar.hpp"

#include <optional>
#include <string>

namespace delta::grfx::editor {
    class EditorState;
    class ViewportService;
} // namespace delta::grfx::editor

namespace delta::grfx {
    class AssetSubsystem;
    class Window;

    namespace input {
        struct InputSnapshot;
    }

    namespace render {
        class RenderServer;
    }

    namespace scene {
        class World;
    }
} // namespace delta::grfx

namespace delta::grfx::editor::imgui {

    class ConsolePanel;
    class ContentPanel;
    class DebugPanel;
    class EditorInteractionController;
    class HierarchyPanel;
    class InspectorPanel;
    class PreviewPanel;
    class SceneViewPanel;
    class ViewFamilyPanel;

    struct EditorShellReport {
        std::optional<std::string> command_action;
    };

    struct EditorShellPanels {
        SceneViewPanel  &scene_view;
        PreviewPanel    &preview;
        HierarchyPanel  &hierarchy;
        InspectorPanel  &inspector;
        ContentPanel    &content;
        ConsolePanel    &console;
        DebugPanel      &debug;
        ViewFamilyPanel &view_family;
    };

    struct EditorShellFrameContext {
        scene::World                &world;
        AssetSubsystem              &asset;
        render::RenderServer        &render;
        Window                      &window;
        input::InputSnapshot const  &input;
        EditorFrameStats const      &stats;
        ViewportService             &viewport_service;
        EditorInteractionController &interaction_controller;
    };

    // EditorShell 负责 editor 外壳、菜单、dockspace 和 status bar，不解释 panel 业务 intent。
    class EditorShell {
      public:
        void drawFrame(EditorState &state, EditorShellPanels panels, EditorShellFrameContext context);

        [[nodiscard]] EditorShellReport drawDockspace(EditorState &state);
        void                            drawStatusBar(EditorState const &state, EditorFrameStats const &stats, int viewport_width, int viewport_height);
        void                            drawOptionalDebugWindows(EditorState &state);

      private:
        static void drawMainMenuBarCallback(void *user_data);

        void drawMainMenuBar();

        EditorDockspace    dockspace_;
        EditorStatusBar    status_bar_;
        EditorState       *active_state_  = nullptr;
        EditorShellReport *active_report_ = nullptr;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_SHELL_HPP
