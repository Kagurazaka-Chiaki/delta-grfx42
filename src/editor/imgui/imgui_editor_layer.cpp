#include "editor/imgui/imgui_editor_layer.hpp"

#include "camera/camera.hpp"
#include "command/compose/composite.hpp"
#include "command/core/command.hpp"
#include "command/core/context.hpp"
#include "command/property/property.hpp"
#include "command/property/schema_set_property.hpp"
#include "command/property/set_property.hpp"
#include "editor/editor_frame_stats.hpp"
#include "editor/editor_layer_config.hpp"
#include "editor/editor_selection.hpp"
#include "editor/imgui/editor_dockspace.hpp"
#include "editor/imgui/editor_shortcuts.hpp"
#include "editor/imgui/editor_status_bar.hpp"
#include "editor/imgui/inspector_panel.hpp"
#include "editor/viewport/viewport_panel.hpp"
#include "engine/subsystem/asset_subsystem.hpp"
#include "input/input_snapshot.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "platform/window.hpp"
#include "render/server/render_server.hpp"
#include "scene/entity.hpp"

#include <imgui.h>

#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include "feature/builtin.hpp"
#include "feature/camera/commands.hpp"
#include "feature/camera/world_camera.hpp"

namespace delta::grfx::editor::imgui {

    ImGuiEditorLayer::ImGuiEditorLayer(EditorLayerConfig config)
        : config_(config)
        , preview_panel_({
              .window_name          = "Preview",
              .camera_input_enabled = false,
              .reset_camera_enabled = false,
          }) {
    }

    ImGuiEditorLayer::~ImGuiEditorLayer() {
        shutdown();
    }

    bool ImGuiEditorLayer::initialize(scene::World const &world) {
        if (initialized_) {
            return true;
        }

        viewport_service_.syncCameraControllers(world);

        initialized_ = true;
        return true;
    }

    void ImGuiEditorLayer::shutdown() {
        if (!initialized_) {
            return;
        }

        render_debug_applied_   = false;
        render_overlay_applied_ = false;
        initialized_            = false;
    }

    void ImGuiEditorLayer::draw(
        scene::World               &world,
        AssetSubsystem             &asset,
        render::RenderServer       &render,
        Window                     &window,
        input::InputSnapshot const &input,
        EditorFrameStats const     &stats
    ) {
        if (!initialized_) {
            return;
        }

        active_world_ = &world;
        if (!render_debug_applied_) {
            core::Status const debug_status = render.setDebugOptions(config_.render_debug);
            if (!core::ok(debug_status)) {
                config_.render_debug = render.debugOptions();
            }
            render_debug_applied_ = true;
        }
        if (!render_overlay_applied_) {
            render.setOverlayOptions(config_.render_overlay);
            render_overlay_applied_ = true;
        }
        validateSelection(world);
        handleKeyboardShortcuts(world, input);
        drawDockspace();
        if (config_.show_hierarchy) {
            applyCommandChanges(hierarchy_panel_.draw(world, selection_, command_host_), world);
        }
        if (config_.show_inspector) {
            auto const                &catalog                    = feature::builtinFeatureCatalog();
            auto const                &scene_registry             = catalog.sceneComponentRegistry();
            auto                       component_command_bindings = catalog.componentCommandBindings();
            InspectorPanelResult const inspector_result           = inspector_panel_.draw(selection_, world, asset.server());
            switch (inspector_result.material_override_action) {
                case MaterialOverrideAction::Set:
                    render.setMaterialOverride(
                        inspector_result.material_override_uri,
                        inspector_result.material_override_desc
                    );
                    break;
                case MaterialOverrideAction::Clear:
                    render.clearMaterialOverride(inspector_result.material_override_uri);
                    break;
                case MaterialOverrideAction::None:
                    break;
            }

            if (inspector_result.schema_property_edit.has_value() && inspector_result.schema_registry != nullptr) {
                SchemaPropertyEditResult const &edit    = *inspector_result.schema_property_edit;
                auto                            command = std::make_unique<command::SchemaSetPropertyCommand>(
                    *inspector_result.schema_registry,
                    scene_registry,
                    component_command_bindings,
                    selection_.entity,
                    edit.component_id,
                    edit.property_id,
                    edit.before_value,
                    edit.after_value
                );
                command::CommandChangeFlags const flags =
                    command_host_.executeCommand(world, selection_, std::move(command));
                applyCommandChanges(flags, world);
                if (edit.property_id == "scene.static_mesh.mesh" && inspector_result.frame_static_mesh_after_commit) {
                    (void) viewport_service_.frameStaticMesh(world, asset.server(), selection_.entity);
                }
            } else if (inspector_result.schema_action_request.has_value()) {
                SchemaActionRequest const &request = *inspector_result.schema_action_request;
                if (!request.command_id.empty()) {
                    applyCommandChanges(command_host_.executeAction(world, selection_, request.command_id), world);
                }
            } else if (inspector_result.camera_edit_committed && inspector_result.before_camera.has_value() && inspector_result.after_camera.has_value()) {
                camera::Camera const &before_camera = *inspector_result.before_camera;
                camera::Camera const &after_camera  = *inspector_result.after_camera;
                scene::EntityId const camera_entity = selection_.entity;
                auto                  command       = std::make_unique<command::CompositeCommand>("Edit Camera");
                command->addCommand(
                    command::makeSetCameraPropertyCommand<math::Vec3>(
                        camera_entity,
                        scene_registry,
                        command::PropertyChangeDesc{
                            .path         = {.value = "scene.camera.position"},
                            .label        = {.value = "Set Camera Position"},
                            .change_flags = command::CommandChangeFlags::Camera,
                        },
                        before_camera.position(),
                        after_camera.position(),
                        [camera_entity](command::CommandContext &context, math::Vec3 const &value) {
                            camera::Camera camera = scene::camera(context.world, camera_entity);
                            camera.setPosition(value);
                            scene::setCamera(context.world, camera_entity, camera);
                        }
                    )
                );
                command->addCommand(
                    command::makeSetCameraPropertyCommand<math::Scalar>(
                        camera_entity,
                        scene_registry,
                        command::PropertyChangeDesc{
                            .path         = {.value = "scene.camera.vertical_fov_y"},
                            .label        = {.value = "Set Camera FOV"},
                            .change_flags = command::CommandChangeFlags::Camera,
                        },
                        before_camera.verticalFovY(),
                        after_camera.verticalFovY(),
                        [camera_entity](command::CommandContext &context, math::Scalar const &value) {
                            camera::Camera camera = scene::camera(context.world, camera_entity);
                            camera.setVerticalFovY(value);
                            scene::setCamera(context.world, camera_entity, camera);
                        }
                    )
                );
                command->addCommand(
                    command::makeSetCameraPropertyCommand<math::Scalar>(
                        camera_entity,
                        scene_registry,
                        command::PropertyChangeDesc{
                            .path         = {.value = "scene.camera.near_plane"},
                            .label        = {.value = "Set Camera Near Plane"},
                            .change_flags = command::CommandChangeFlags::Camera,
                        },
                        before_camera.nearPlane(),
                        after_camera.nearPlane(),
                        [camera_entity](command::CommandContext &context, math::Scalar const &value) {
                            camera::Camera camera = scene::camera(context.world, camera_entity);
                            camera.setNearPlane(value);
                            scene::setCamera(context.world, camera_entity, camera);
                        }
                    )
                );
                command->addCommand(
                    command::makeSetCameraPropertyCommand<math::Scalar>(
                        camera_entity,
                        scene_registry,
                        command::PropertyChangeDesc{
                            .path         = {.value = "scene.camera.far_plane"},
                            .label        = {.value = "Set Camera Far Plane"},
                            .change_flags = command::CommandChangeFlags::Camera,
                        },
                        before_camera.farPlane(),
                        after_camera.farPlane(),
                        [camera_entity](command::CommandContext &context, math::Scalar const &value) {
                            camera::Camera camera = scene::camera(context.world, camera_entity);
                            camera.setFarPlane(value);
                            scene::setCamera(context.world, camera_entity, camera);
                        }
                    )
                );

                command::CommandChangeFlags const flags =
                    command_host_.executeCommand(world, selection_, std::move(command));
                applyCommandChanges(flags, world);
            } else if (inspector_result.camera_changed) {
                viewport_service_.syncCameraControllers(world);
            } else if (inspector_result.transform_changed) {
                viewport_service_.syncCameraControllers(world);
            }
        }
        viewport_service_.beginFrame();
        if (config_.show_viewport) {
            viewport::ViewportPanelState const viewport_state = viewport_panel_.draw(render);
            viewport_service_.submitPanelState(viewport_state);
            if (viewport_state.reset_camera_requested) {
                resetCamera(world, scene::findMainCameraEntity(world));
            }
        }
        if (config_.show_preview) {
            viewport_service_.submitPanelState(preview_panel_.draw(render));
        }
        viewport_service_.update(world, render, input, stats.delta_seconds);
        window.setCursorMode(
            viewport_service_.cursorCaptureRequested() ? WindowCursorMode::Disabled : WindowCursorMode::Normal
        );
        if (config_.show_content) {
            content_panel_.draw(asset.server());
        }
        if (config_.show_console) {
            applyCommandChanges(console_panel_.draw(world, selection_, command_host_), world);
        }
        if (config_.show_debug_panel) {
            if (debug_panel_.draw(
                    config_.render_debug,
                    config_.render_overlay,
                    render.lastCompletedFrameDebugSnapshot(),
                    config_.debug_texture_view_request
                )) {
                core::Status const debug_status = render.setDebugOptions(config_.render_debug);
                if (!core::ok(debug_status)) {
                    config_.render_debug = render.debugOptions();
                }
                render.setOverlayOptions(config_.render_overlay);
                render.setDebugTextureViewRequest(config_.debug_texture_view_request);
            }
        }
        if (config_.show_view_family) {
            view_family_panel_.draw(render.lastCompletedViewFamily());
        }
        if (config_.show_status_bar) {
            status_bar_.draw(stats, viewport_panel_.width(), viewport_panel_.height());
        }
        drawOptionalDebugWindows();
        active_world_ = nullptr;
    }

    void ImGuiEditorLayer::drawMainMenuBarCallback(void *user_data) {
        auto *layer = static_cast<ImGuiEditorLayer *>(user_data);
        layer->drawMainMenuBar();
    }

    void ImGuiEditorLayer::handleKeyboardShortcuts(scene::World &world, input::InputSnapshot const &input) {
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

    void ImGuiEditorLayer::executeCommandAction(std::string_view action_id, scene::World &world) {
        applyCommandChanges(command_host_.executeAction(world, selection_, action_id), world);
    }

    void ImGuiEditorLayer::applyCommandChanges(command::CommandChangeFlags flags, scene::World &world) {
        if (command::hasFlag(flags, command::CommandChangeFlags::Camera) ||
            command::hasFlag(flags, command::CommandChangeFlags::Transform)) {
            viewport_service_.syncCameraControllers(world);
        }
    }

    void ImGuiEditorLayer::drawDockspace() {
        float const reserved_bottom_height =
            config_.show_status_bar ? EditorStatusBar::height() : 0.0F;
        dockspace_.draw(
            EditorDockspaceDesc{
                .window_name            = "Editor",
                .dockspace_id_name      = "EditorDockSpace",
                .reserved_bottom_height = reserved_bottom_height,
                .draw_menu_bar          = &ImGuiEditorLayer::drawMainMenuBarCallback,
                .user_data              = this,
            }
        );
    }

    void ImGuiEditorLayer::drawMainMenuBar() {
        if (!ImGui::BeginMenuBar()) {
            return;
        }

        if (ImGui::BeginMenu("File")) {
            ImGui::MenuItem("New Scene", nullptr, false, false);
            ImGui::MenuItem("Open Scene", nullptr, false, false);
            ImGui::MenuItem("Save Scene", nullptr, false, false);
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Edit")) {
            bool const        can_undo   = command_host_.canUndo();
            bool const        can_redo   = command_host_.canRedo();
            std::string const undo_label = can_undo ? "Undo " + std::string{command_host_.undoName()} : "Undo";
            std::string const redo_label = can_redo ? "Redo " + std::string{command_host_.redoName()} : "Redo";

            if (!can_undo) {
                ImGui::BeginDisabled();
            }
            if (ImGui::MenuItem(undo_label.c_str(), "Ctrl+Z") && active_world_ != nullptr) {
                executeCommandAction("edit.undo", *active_world_);
            }
            if (!can_undo) {
                ImGui::EndDisabled();
            }

            if (!can_redo) {
                ImGui::BeginDisabled();
            }
            if (ImGui::MenuItem(redo_label.c_str(), "Ctrl+Y") && active_world_ != nullptr) {
                executeCommandAction("edit.redo", *active_world_);
            }
            if (!can_redo) {
                ImGui::EndDisabled();
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Hierarchy", nullptr, &config_.show_hierarchy);
            ImGui::MenuItem("Inspector", nullptr, &config_.show_inspector);
            ImGui::MenuItem("Viewport", nullptr, &config_.show_viewport);
            ImGui::MenuItem("Preview", nullptr, &config_.show_preview);
            ImGui::MenuItem("Content", nullptr, &config_.show_content);
            ImGui::MenuItem("Console", nullptr, &config_.show_console);
            ImGui::MenuItem("Debug", nullptr, &config_.show_debug_panel);
            ImGui::MenuItem("View Family", nullptr, &config_.show_view_family);
            ImGui::MenuItem("Status Bar", nullptr, &config_.show_status_bar);
            ImGui::Separator();
            if (ImGui::MenuItem("Reset Layout")) {
                dockspace_.requestResetLayout();
            }
            ImGui::Separator();
            ImGui::MenuItem("ImGui Demo", nullptr, &config_.show_demo_window);
            ImGui::MenuItem("ImGui Metrics", nullptr, &config_.show_metrics_window);
            ImGui::EndMenu();
        }

        ImGui::EndMenuBar();
    }

    void ImGuiEditorLayer::drawOptionalDebugWindows() {
        if (config_.show_demo_window) {
            ImGui::ShowDemoWindow(&config_.show_demo_window);
        }

        if (config_.show_metrics_window) {
            ImGui::ShowMetricsWindow(&config_.show_metrics_window);
        }
    }

    void ImGuiEditorLayer::resetCamera(scene::World &world, scene::EntityId camera_entity) {
        applyCommandChanges(command_host_.resetCamera(world, selection_, camera_entity), world);
    }

    void ImGuiEditorLayer::validateSelection(scene::World const &world) {
        (void) editor::validateSelection(selection_, world);
    }

} // namespace delta::grfx::editor::imgui
