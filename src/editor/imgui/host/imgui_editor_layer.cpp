#include "editor/imgui/host/imgui_editor_layer.hpp"

#include "editor/editor_frame_stats.hpp"
#include "engine/subsystem/asset_subsystem.hpp"
#include "input/input_snapshot.hpp"
#include "platform/window.hpp"
#include "render/server/render_server.hpp"

#include <utility>

namespace delta::grfx::editor::imgui {

    ImGuiEditorLayer::ImGuiEditorLayer(EditorLayerConfig config)
        : state_(std::move(config))
        , interaction_controller_(state_, viewport_service_) {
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

        state_.renderDebug().resetApplyState();
        initialized_ = false;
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

        shell_.drawFrame(
            state_,
            EditorShellPanels{
                .scene_view  = scene_view_panel_,
                .preview     = preview_panel_,
                .hierarchy   = hierarchy_panel_,
                .inspector   = inspector_panel_,
                .content     = content_panel_,
                .console     = console_panel_,
                .debug       = debug_panel_,
                .view_family = view_family_panel_,
            },
            EditorShellFrameContext{
                .world                  = world,
                .asset                  = asset,
                .render                 = render,
                .window                 = window,
                .input                  = input,
                .stats                  = stats,
                .viewport_service       = viewport_service_,
                .interaction_controller = interaction_controller_,
            }
        );
    }

} // namespace delta::grfx::editor::imgui
