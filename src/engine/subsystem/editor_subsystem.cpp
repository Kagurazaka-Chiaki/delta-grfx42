#include "engine/subsystem/editor_subsystem.hpp"

#include "core/logger.hpp"
#include "editor/editor_frame_stats.hpp"
#include "editor/editor_layer_config.hpp"
#include "engine/subsystem/asset_subsystem.hpp"
#include "engine/subsystem/input_subsystem.hpp"
#include "engine/subsystem/render_subsystem.hpp"
#include "engine/subsystem/scene_subsystem.hpp"
#include "platform/window.hpp"
#include "ui/imgui_layer.hpp"

#include <utility>

namespace delta::grfx {

    core::Status EditorSubsystem::startup(
        InputSubsystem   &input,
        AssetSubsystem   &asset,
        SceneSubsystem   &scene,
        RenderSubsystem  &render,
        ImGuiLayerConfig  imgui_config,
        EditorLayerConfig editor_config
    ) {
        DELTA_GRFX_LOG_INFO("Starting editor subsystem.");
        input_  = &input;
        asset_  = &asset;
        scene_  = &scene;
        render_ = &render;

        core::Status imgui_status = imgui_layer_.initialize(render_->window(), std::move(imgui_config));
        if (!core::ok(imgui_status)) {
            shutdown();
            return core::fail(
                imgui_status.error().code,
                "Failed to initialize ImGui layer: " + imgui_status.error().message
            );
        }

        editor_layer_.emplace(editor_config);
        if (!editor_layer_->initialize(scene_->world())) {
            shutdown();
            return core::fail(core::ErrorCode::RuntimeError, "Failed to initialize editor layer.");
        }

        return {};
    }

    void EditorSubsystem::shutdown() {
        if (render_ != nullptr) {
            render_->window().setCursorMode(WindowCursorMode::Normal);
        }
        editor_layer_.reset();
        imgui_layer_.shutdown();
        render_ = nullptr;
        scene_  = nullptr;
        asset_  = nullptr;
        input_  = nullptr;
    }

    void EditorSubsystem::beginFrame() {
        imgui_layer_.beginFrame();
    }

    void EditorSubsystem::update(float dt) {
        EditorFrameStats stats{};
        stats.delta_seconds = dt;
        update(dt, stats);
    }

    void EditorSubsystem::update(float, EditorFrameStats const &stats) {
        if (!editor_layer_.has_value() || input_ == nullptr || asset_ == nullptr || scene_ == nullptr ||
            render_ == nullptr) {
            return;
        }

        editor_layer_->draw(scene_->world(), *asset_, render_->server(), render_->window(), input_->snapshot(), stats);
    }

    void EditorSubsystem::endFrame() {
        imgui_layer_.render();
    }

} // namespace delta::grfx
