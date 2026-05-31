#ifndef DELTA_GRFX_ENGINE_ENGINE_HPP
#define DELTA_GRFX_ENGINE_ENGINE_HPP

#include "core/result.hpp"
#include "engine/frame_timer.hpp"
#include "engine/subsystem/asset_subsystem.hpp"
#include "engine/subsystem/editor_subsystem.hpp"
#include "engine/subsystem/input_subsystem.hpp"
#include "engine/subsystem/render_subsystem.hpp"
#include "engine/subsystem/scene_subsystem.hpp"
#include "engine/subsystem/window_subsystem.hpp"
#include "platform/window.hpp"
#include "ui/imgui_layer.hpp"

#include <cstddef>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "runtime/access.hpp"
#include "runtime/frame.hpp"
#include "runtime/layer.hpp"

namespace delta::grfx {

    enum class ThreadingMode {
        SingleThread,
        MultiThread,
    };

    struct RuntimeViewportConfig {
        bool        enabled = false;
        bool        present = false;
        std::string name    = "Runtime";
        int         width   = 1280;
        int         height  = 720;
    };

    struct AppConfig {
        std::string           app_name;
        std::filesystem::path root_path;
        WindowDesc            window;
        AssetSubsystemConfig  asset;
        ImGuiLayerConfig      imgui;
        EditorLayerConfig     editor;
        RenderSubsystemDesc   render;
        RuntimeViewportConfig runtime_viewport;
        ThreadingMode         threading     = ThreadingMode::SingleThread;
        bool                  enable_editor = true;
    };

    class Engine {
      public:
        Engine()                          = default;
        Engine(Engine const &)            = delete;
        Engine &operator=(Engine const &) = delete;
        Engine(Engine &&)                 = delete;
        Engine &operator=(Engine &&)      = delete;
        ~Engine();

        core::Status initialize(AppConfig const &config);
        void         shutdown();
        bool         isRunning() const;
        bool         isInitialized() const noexcept;
        void         tick();

        bool                                        addLayer(std::unique_ptr<runtime::RuntimeLayer> layer);
        void                                        setFrameCallback(runtime::RuntimeFrameCallback callback);
        [[nodiscard]] runtime::RuntimeAccess       &runtime() noexcept;
        [[nodiscard]] runtime::RuntimeAccess const &runtime() const noexcept;

        int exitCode() const;

      private:
        [[nodiscard]] static AppConfig resolveConfig(AppConfig config);
        [[nodiscard]] core::Status     isSupportedConfig(AppConfig const &config);
        [[nodiscard]] bool             attachLayers();
        void                           detachLayers();
        void                           runFrame(float dt);
        void                           submitRuntimeViewport();
        void                           updateWindowTitle(float dt);

        WindowSubsystem                                     window_;
        InputSubsystem                                      input_;
        AssetSubsystem                                      asset_;
        SceneSubsystem                                      scene_;
        RenderSubsystem                                     render_;
        EditorSubsystem                                     editor_;
        FrameTimer                                          frame_timer_;
        std::optional<runtime::RuntimeAccess>               runtime_;
        std::vector<std::unique_ptr<runtime::RuntimeLayer>> layers_;
        runtime::RuntimeFrameCallback                       frame_callback_;
        RuntimeViewportConfig                               runtime_viewport_;
        std::string                                         base_window_title_;

        float       title_update_accumulator_ = 0.0F;
        std::size_t attached_layer_count_     = 0;
        int         exit_code_                = 0;
        bool        initialized_              = false;
        bool        editor_enabled_           = true;
    };

} // namespace delta::grfx

#endif // DELTA_GRFX_ENGINE_ENGINE_HPP
