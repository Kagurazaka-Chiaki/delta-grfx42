#include "editor/imgui/host/editor_shell.hpp"

#include "command/core/command.hpp"
#include "editor/editor_command_host.hpp"
#include "editor/editor_state.hpp"
#include "editor/imgui/host/editor_interaction_controller.hpp"
#include "editor/imgui/panels/console_panel.hpp"
#include "editor/imgui/panels/content_panel.hpp"
#include "editor/imgui/panels/debug_panel.hpp"
#include "editor/imgui/panels/hierarchy_panel.hpp"
#include "editor/imgui/panels/inspector_panel.hpp"
#include "editor/imgui/panels/scene_view_panel.hpp"
#include "editor/imgui/panels/view_family_panel.hpp"
#include "editor/viewport/viewport_service.hpp"
#include "engine/subsystem/asset_subsystem.hpp"
#include "platform/window.hpp"
#include "render/server/render_server.hpp"
#include "scene/entity.hpp"

#include <imgui.h>

#include <string>

#include "feature/camera/world_camera.hpp"

namespace delta::grfx::editor::imgui {

    void EditorShell::drawFrame(EditorState &state, EditorShellPanels panels, EditorShellFrameContext context) {
        EditorLayoutState        &layout        = state.layout();
        EditorRenderDebugSession &debug_session = state.renderDebug();
        context.interaction_controller.beginFrame(context.world, context.render);
        context.interaction_controller.handleKeyboardShortcuts(context.world, context.input);
        EditorShellReport const shell_report = drawDockspace(state);
        if (shell_report.command_action.has_value()) {
            context.interaction_controller.executeCommandAction(*shell_report.command_action, context.world);
        }
        if (layout.show_hierarchy) {
            HierarchyPanelReport const        hierarchy_report = panels.hierarchy.draw(context.world, state.selection());
            HierarchyInteractionOutcome const hierarchy_outcome =
                context.interaction_controller.handleHierarchyReport(hierarchy_report, context.world);
            if (hierarchy_outcome.reparent_attempted) {
                panels.hierarchy.setReparentCommandSucceeded(hierarchy_outcome.reparent_succeeded);
            }
        }
        if (layout.show_inspector) {
            InspectorPanelReport const inspector_result =
                panels.inspector.draw(state.selection(), context.world, context.asset.server());
            context.interaction_controller.handleInspectorReport(
                inspector_result,
                context.world,
                context.asset.server(),
                context.render
            );
        }

        context.viewport_service.beginFrame();
        if (layout.show_viewport) {
            viewport::SceneViewPanelState const viewport_state = panels.scene_view.draw(context.render);
            context.viewport_service.submitSceneViewPanelState(viewport_state);
            if (viewport_state.reset_camera_requested) {
                context.interaction_controller.resetCamera(
                    context.world,
                    scene::findMainCameraEntity(context.world)
                );
            }
        }
        if (layout.show_preview) {
            context.viewport_service.submitSceneViewPanelState(panels.preview.draw(context.render));
        }
        context.viewport_service.updateAndSubmit(context.world, context.render, context.input, context.stats.delta_seconds);
        context.window.setCursorMode(
            context.viewport_service.cursorCaptureRequested() ? WindowCursorMode::Disabled : WindowCursorMode::Normal
        );

        if (layout.show_content) {
            panels.content.draw(context.asset.server());
        }
        if (layout.show_console) {
            command::CommandChangeFlags const console_flags =
                panels.console.draw(context.world, state.selection(), state.commandHost());
            context.interaction_controller.applyCommandChanges(console_flags, context.world);
        }
        if (layout.show_debug_panel) {
            DebugPanelReport const debug_report = panels.debug.draw(
                debug_session.debug_options,
                debug_session.overlay_options,
                context.render.lastCompletedFrameDebugSnapshot(),
                debug_session.texture_view_request
            );
            if (debug_report.changed) {
                context.interaction_controller.handleDebugPanelChanged(context.render);
            }
        }
        if (layout.show_view_family) {
            panels.view_family.draw(context.render.lastCompletedViewFamily());
        }
        drawStatusBar(state, context.stats, panels.scene_view.width(), panels.scene_view.height());
        drawOptionalDebugWindows(state);
    }

    EditorShellReport EditorShell::drawDockspace(EditorState &state) {
        EditorShellReport report{};
        active_state_  = &state;
        active_report_ = &report;

        float const reserved_bottom_height =
            state.layout().show_status_bar ? EditorStatusBar::height() : 0.0F;
        dockspace_.draw(
            EditorDockspaceDesc{
                .window_name            = "Editor",
                .dockspace_id_name      = "EditorDockSpace",
                .reserved_bottom_height = reserved_bottom_height,
                .draw_menu_bar          = &EditorShell::drawMainMenuBarCallback,
                .user_data              = this,
            }
        );

        active_state_  = nullptr;
        active_report_ = nullptr;
        return report;
    }

    void EditorShell::drawStatusBar(
        EditorState const      &state,
        EditorFrameStats const &stats,
        int                     viewport_width,
        int                     viewport_height
    ) {
        if (state.layout().show_status_bar) {
            status_bar_.draw(stats, viewport_width, viewport_height);
        }
    }

    void EditorShell::drawOptionalDebugWindows(EditorState &state) {
        EditorLayoutState &layout = state.layout();
        if (layout.show_demo_window) {
            ImGui::ShowDemoWindow(&layout.show_demo_window);
        }

        if (layout.show_metrics_window) {
            ImGui::ShowMetricsWindow(&layout.show_metrics_window);
        }
    }

    void EditorShell::drawMainMenuBarCallback(void *user_data) {
        auto *shell = static_cast<EditorShell *>(user_data);
        shell->drawMainMenuBar();
    }

    void EditorShell::drawMainMenuBar() {
        if (active_state_ == nullptr || active_report_ == nullptr || !ImGui::BeginMenuBar()) {
            return;
        }

        EditorLayoutState &layout       = active_state_->layout();
        EditorCommandHost &command_host = active_state_->commandHost();

        if (ImGui::BeginMenu("File")) {
            ImGui::MenuItem("New Scene", nullptr, false, false);
            ImGui::MenuItem("Open Scene", nullptr, false, false);
            ImGui::MenuItem("Save Scene", nullptr, false, false);
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Edit")) {
            bool const        can_undo   = command_host.canUndo();
            bool const        can_redo   = command_host.canRedo();
            std::string const undo_label = can_undo ? "Undo " + std::string{command_host.undoName()} : "Undo";
            std::string const redo_label = can_redo ? "Redo " + std::string{command_host.redoName()} : "Redo";

            if (!can_undo) {
                ImGui::BeginDisabled();
            }
            if (ImGui::MenuItem(undo_label.c_str(), "Ctrl+Z")) {
                active_report_->command_action = "edit.undo";
            }
            if (!can_undo) {
                ImGui::EndDisabled();
            }

            if (!can_redo) {
                ImGui::BeginDisabled();
            }
            if (ImGui::MenuItem(redo_label.c_str(), "Ctrl+Y")) {
                active_report_->command_action = "edit.redo";
            }
            if (!can_redo) {
                ImGui::EndDisabled();
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Hierarchy", nullptr, &layout.show_hierarchy);
            ImGui::MenuItem("Inspector", nullptr, &layout.show_inspector);
            ImGui::MenuItem("Scene View", nullptr, &layout.show_viewport);
            ImGui::MenuItem("Preview", nullptr, &layout.show_preview);
            ImGui::MenuItem("Content", nullptr, &layout.show_content);
            ImGui::MenuItem("Console", nullptr, &layout.show_console);
            ImGui::MenuItem("Debug", nullptr, &layout.show_debug_panel);
            ImGui::MenuItem("View Family", nullptr, &layout.show_view_family);
            ImGui::MenuItem("Status Bar", nullptr, &layout.show_status_bar);
            ImGui::Separator();
            if (ImGui::MenuItem("Reset Layout")) {
                dockspace_.requestResetLayout();
            }
            ImGui::Separator();
            ImGui::MenuItem("ImGui Demo", nullptr, &layout.show_demo_window);
            ImGui::MenuItem("ImGui Metrics", nullptr, &layout.show_metrics_window);
            ImGui::EndMenu();
        }

        ImGui::EndMenuBar();
    }

} // namespace delta::grfx::editor::imgui
