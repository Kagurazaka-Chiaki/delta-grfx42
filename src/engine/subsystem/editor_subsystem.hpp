#ifndef DELTA_GRFX_ENGINE_SUBSYSTEM_EDITOR_SUBSYSTEM_HPP
#define DELTA_GRFX_ENGINE_SUBSYSTEM_EDITOR_SUBSYSTEM_HPP

#include "core/result.hpp"
#include "editor/editor_frame_stats.hpp"
#include "editor/editor_layer_config.hpp"
#include "editor/imgui/host/imgui_editor_layer.hpp"
#include "engine/subsystem.hpp"
#include "ui/imgui_layer.hpp"

#include <optional>

namespace delta::grfx {

    class AssetSubsystem;
    class InputSubsystem;
    class RenderSubsystem;
    class SceneSubsystem;

    // EditorSubsystem 是 editor 层的生命周期和依赖汇聚边界。
    // 它组合 UI、输入、场景、资源和渲染能力，但长期 mutation 应收敛到 Command。
    class EditorSubsystem : public Subsystem {
      public:
        using Subsystem::startup;

        core::Status startup(
            InputSubsystem   &input,
            AssetSubsystem   &asset,
            SceneSubsystem   &scene,
            RenderSubsystem  &render,
            ImGuiLayerConfig  imgui_config,
            EditorLayerConfig editor_config
        );
        void shutdown() override;
        void beginFrame() override;
        void update(float dt) override;
        void update(float dt, EditorFrameStats const &stats);
        void endFrame() override;

      private:
        InputSubsystem                                *input_  = nullptr;
        AssetSubsystem                                *asset_  = nullptr;
        SceneSubsystem                                *scene_  = nullptr;
        RenderSubsystem                               *render_ = nullptr;
        ImGuiLayer                                     imgui_layer_;
        std::optional<editor::imgui::ImGuiEditorLayer> editor_layer_;
    };

} // namespace delta::grfx

#endif // DELTA_GRFX_ENGINE_SUBSYSTEM_EDITOR_SUBSYSTEM_HPP
