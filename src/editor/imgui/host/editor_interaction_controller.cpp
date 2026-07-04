#include "editor/imgui/host/editor_interaction_controller.hpp"

#include "editor/editor_command_host.hpp"
#include "editor/editor_selection.hpp"
#include "editor/editor_state.hpp"
#include "editor/imgui/host/editor_shortcuts.hpp"
#include "editor/imgui/panels/hierarchy_panel.hpp"
#include "editor/imgui/panels/inspector_panel.hpp"
#include "editor/viewport/viewport_service.hpp"
#include "input/input_snapshot.hpp"
#include "render/server/render_server.hpp"
#include "scene/world.hpp"

#include <imgui.h>

namespace delta::grfx::editor::imgui {

    EditorInteractionController::EditorInteractionController(EditorState &state, ViewportService &viewport_service)
        : state_(state)
        , viewport_service_(viewport_service) {
    }

    void EditorInteractionController::beginFrame(scene::World const &world, render::RenderServer &render) {
        EditorRenderDebugSession &debug_session = state_.renderDebug();
        if (!debug_session.debug_options_applied) {
            core::Status const debug_status = render.setDebugOptions(debug_session.debug_options);
            if (!core::ok(debug_status)) {
                debug_session.debug_options = render.debugOptions();
            }
            debug_session.debug_options_applied = true;
        }
        if (!debug_session.overlay_options_applied) {
            render.setOverlayOptions(debug_session.overlay_options);
            debug_session.overlay_options_applied = true;
        }

        (void) editor::validateSelection(state_.selection(), world);
    }

    void EditorInteractionController::handleKeyboardShortcuts(
        scene::World               &world,
        input::InputSnapshot const &input
    ) {
        ImGuiIO const &io = ImGui::GetIO();
        switch (editorShortcutAction(input, io.WantTextInput)) {
            case EditorShortcutAction::Undo:
                executeCommandAction("edit.undo", world);
                break;
            case EditorShortcutAction::Redo:
                executeCommandAction("edit.redo", world);
                break;
            case EditorShortcutAction::None:
                break;
        }
    }

    void EditorInteractionController::executeCommandAction(std::string_view action_id, scene::World &world) {
        applyCommandChanges(state_.commandHost().executeAction(world, state_.selection(), action_id), world);
    }

    void EditorInteractionController::applyCommandChanges(command::CommandChangeFlags flags, scene::World &world) {
        if (command::hasFlag(flags, command::CommandChangeFlags::Camera) ||
            command::hasFlag(flags, command::CommandChangeFlags::Transform)) {
            viewport_service_.syncCameraControllers(world);
        }
    }

    HierarchyInteractionOutcome EditorInteractionController::handleHierarchyReport(
        HierarchyPanelReport const &report,
        scene::World               &world
    ) {
        if (!report.reparent.has_value()) {
            return {};
        }

        HierarchyReparentIntent const    &intent = *report.reparent;
        command::CommandChangeFlags const flags =
            state_.commandHost().reparentEntity(world, state_.selection(), intent.entity, intent.parent);
        applyCommandChanges(flags, world);
        return HierarchyInteractionOutcome{
            .reparent_attempted = true,
            .reparent_succeeded = command::hasAny(flags),
        };
    }

    void EditorInteractionController::handleInspectorReport(
        InspectorPanelReport const &report,
        scene::World               &world,
        asset::AssetServer const   &asset_server,
        render::RenderServer       &render
    ) {
        EditorSelection   &selection    = state_.selection();
        EditorCommandHost &command_host = state_.commandHost();
        switch (report.render_session.material_override_action) {
            case MaterialOverrideAction::Set:
                render.setMaterialOverride(
                    report.render_session.material_override_uri,
                    report.render_session.material_override_desc
                );
                break;
            case MaterialOverrideAction::Clear:
                render.clearMaterialOverride(report.render_session.material_override_uri);
                break;
            case MaterialOverrideAction::None:
                break;
        }

        if (report.scene_commit.schema_property_edit.has_value() && report.schema_registry != nullptr) {
            SchemaPropertyEditPayload const  &edit  = *report.scene_commit.schema_property_edit;
            command::CommandChangeFlags const flags = command_host.setSchemaProperty(
                world,
                selection,
                *report.schema_registry,
                selection.entity,
                edit.component_id,
                edit.property_id,
                edit.before_value,
                edit.after_value
            );
            applyCommandChanges(flags, world);
            if (edit.property_id == "scene.static_mesh.mesh" &&
                report.viewport_intent.frame_static_mesh_after_commit) {
                (void) viewport_service_.frameStaticMesh(world, asset_server, selection.entity);
            }
        } else if (report.scene_commit.schema_action_request.has_value()) {
            SchemaActionRequest const &request = *report.scene_commit.schema_action_request;
            if (!request.command_id.empty()) {
                applyCommandChanges(command_host.executeAction(world, selection, request.command_id), world);
            }
        } else if (report.viewport_intent.camera_changed || report.viewport_intent.transform_changed) {
            viewport_service_.syncCameraControllers(world);
        }
    }

    void EditorInteractionController::handleDebugPanelChanged(render::RenderServer &render) {
        EditorRenderDebugSession &debug_session = state_.renderDebug();
        core::Status const        debug_status  = render.setDebugOptions(debug_session.debug_options);
        if (!core::ok(debug_status)) {
            debug_session.debug_options = render.debugOptions();
        }
        render.setOverlayOptions(debug_session.overlay_options);
        render.setDebugTextureViewRequest(debug_session.texture_view_request);
    }

    void EditorInteractionController::resetCamera(scene::World &world, scene::EntityId camera_entity) {
        applyCommandChanges(state_.commandHost().resetCameraPose(world, state_.selection(), camera_entity), world);
    }

} // namespace delta::grfx::editor::imgui
