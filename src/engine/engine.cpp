#include "engine/engine.hpp"

#include "editor/editor_frame_stats.hpp"

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <utility>

#include "runtime/access.hpp"
#include "runtime/frame.hpp"
#include "runtime/layer.hpp"

namespace delta::grfx {

    namespace {

        constexpr float kTitleUpdateIntervalSeconds = 0.5F;

    } // namespace

    Engine::~Engine() {
        shutdown();
    }

    core::Status Engine::initialize(AppConfig const &config) {
        if (initialized_) {
            return {};
        }

        AppConfig    resolved_config = resolveConfig(config);
        core::Status config_status   = isSupportedConfig(resolved_config);
        if (!core::ok(config_status)) {
            exit_code_ = EXIT_FAILURE;
            return config_status;
        }

        base_window_title_         = resolved_config.window.title;
        core::Status window_status = window_.startup(resolved_config.window);
        if (!core::ok(window_status)) {
            exit_code_ = EXIT_FAILURE;
            shutdown();
            return core::fail(
                window_status.error().code,
                "Failed to start window subsystem: " + window_status.error().message
            );
        }

        input_.startup(window_);
        core::Status asset_status = asset_.startup(resolved_config.asset);
        if (!core::ok(asset_status)) {
            exit_code_ = EXIT_FAILURE;
            shutdown();
            return core::fail(
                asset_status.error().code,
                "Failed to start asset subsystem: " + asset_status.error().message
            );
        }

        scene_.startup(asset_);

        core::Status render_status = render_.startup(resolved_config.render, window_, asset_);
        if (!core::ok(render_status)) {
            exit_code_ = EXIT_FAILURE;
            shutdown();
            return core::fail(
                render_status.error().code,
                "Failed to start render subsystem: " + render_status.error().message
            );
        }

        editor_enabled_ = resolved_config.enable_editor;
        if (editor_enabled_) {
            core::Status editor_status = editor_.startup(
                input_,
                asset_,
                scene_,
                render_,
                resolved_config.imgui,
                resolved_config.editor
            );
            if (!core::ok(editor_status)) {
                exit_code_ = EXIT_FAILURE;
                shutdown();
                return core::fail(
                    editor_status.error().code,
                    "Failed to start editor subsystem: " + editor_status.error().message
                );
            }
        }

        runtime_viewport_ = std::move(resolved_config.runtime_viewport);
        runtime_.emplace(asset_, scene_, render_, input_);
        if (!attachLayers()) {
            exit_code_ = EXIT_FAILURE;
            shutdown();
            return core::fail(core::ErrorCode::RuntimeError, "Failed to attach application layers.");
        }

        frame_timer_.reset();
        title_update_accumulator_ = 0.0F;
        initialized_              = true;
        exit_code_                = EXIT_SUCCESS;
        return {};
    }

    void Engine::shutdown() {
        detachLayers();
        runtime_.reset();
        editor_.shutdown();
        render_.shutdown();
        scene_.shutdown();
        asset_.shutdown();
        input_.shutdown();
        window_.shutdown();
        frame_timer_.reset();
        base_window_title_.clear();
        runtime_viewport_         = {};
        title_update_accumulator_ = 0.0F;
        initialized_              = false;
        editor_enabled_           = true;
    }

    bool Engine::isRunning() const {
        return window_.isOpen();
    }

    bool Engine::isInitialized() const noexcept {
        return initialized_;
    }

    void Engine::tick() {
        if (!window_.isOpen()) {
            return;
        }

        float const dt = frame_timer_.tick();
        runFrame(dt);
        if (window_.isOpen()) {
            updateWindowTitle(dt);
            window_.swapBuffers();
        }
    }

    bool Engine::addLayer(std::unique_ptr<runtime::RuntimeLayer> layer) {
        if (initialized_ || layer == nullptr) {
            return false;
        }

        layers_.push_back(std::move(layer));
        return true;
    }

    void Engine::setFrameCallback(runtime::RuntimeFrameCallback callback) {
        frame_callback_ = std::move(callback);
    }

    runtime::RuntimeAccess &Engine::runtime() noexcept {
        return *runtime_;
    }

    runtime::RuntimeAccess const &Engine::runtime() const noexcept {
        return *runtime_;
    }

    int Engine::exitCode() const {
        return exit_code_;
    }

    AppConfig Engine::resolveConfig(AppConfig config) {
        if (!config.root_path.empty() && config.asset.content_root.is_relative()) {
            config.asset.content_root = config.root_path / config.asset.content_root;
        }
        return config;
    }

    core::Status Engine::isSupportedConfig(AppConfig const &config) {
        if (config.threading != ThreadingMode::SingleThread) {
            return core::fail(
                core::ErrorCode::UnsupportedOperation,
                "Only single-threaded runtime mode is supported in the current runtime API layer."
            );
        }

        return {};
    }

    bool Engine::attachLayers() {
        if (!runtime_.has_value()) {
            return false;
        }

        attached_layer_count_ = 0;
        for (std::unique_ptr<runtime::RuntimeLayer> const &layer: layers_) {
            if (!layer->onAttach(*runtime_)) {
                return false;
            }
            ++attached_layer_count_;
        }
        return true;
    }

    void Engine::detachLayers() {
        if (!runtime_.has_value() || attached_layer_count_ == 0) {
            attached_layer_count_ = 0;
            return;
        }

        for (std::size_t index = attached_layer_count_; index > 0; --index) {
            layers_[index - 1]->onDetach(*runtime_);
        }
        attached_layer_count_ = 0;
    }

    void Engine::runFrame(float dt) {
        window_.pollEvents();

        if (!window_.isOpen()) {
            return;
        }

        input_.beginFrame();
        input_.update(dt);

        EditorFrameStats const editor_stats{
            frame_timer_.deltaSeconds(),
            frame_timer_.rawDeltaSeconds(),
            frame_timer_.smoothedFrameSeconds(),
            frame_timer_.smoothedFps(),
            frame_timer_.elapsedSeconds(),
        };

        runtime::RuntimeFrame frame{*runtime_, dt, editor_stats};
        render_.beginFrame();

        if (frame_callback_) {
            frame_callback_(frame);
        }
        for (std::unique_ptr<runtime::RuntimeLayer> const &layer: layers_) {
            layer->onUpdate(frame);
        }

        if (editor_enabled_) {
            editor_.beginFrame();
            for (std::unique_ptr<runtime::RuntimeLayer> const &layer: layers_) {
                layer->onUi(frame);
            }
            editor_.update(dt, editor_stats);
        }
        submitRuntimeViewport();

        scene_.update(dt);

        render_.render(scene_.world());
        if (runtime_viewport_.enabled && runtime_viewport_.present) {
            (void) render_.server().presentViewportToDefaultFramebuffer(
                runtime_viewport_.name.c_str(),
                window_.framebufferSize()
            );
        }
        render_.endFrame();

        if (editor_enabled_) {
            editor_.endFrame();
        }
        input_.endFrame();
    }

    void Engine::submitRuntimeViewport() {
        if (!runtime_viewport_.enabled) {
            return;
        }

        render::ViewportRenderTargetState const target_result = render_.server().prepareViewportRenderTarget({
            .viewport_name = runtime_viewport_.name.c_str(),
            .width         = runtime_viewport_.width,
            .height        = runtime_viewport_.height,
        });
        if (!target_result.available) {
            return;
        }

        render_.server().submitPreparedViewportRequest({
            .viewport_name = runtime_viewport_.name,
            .viewport      = {
                              .x      = 0,
                              .y      = 0,
                              .width  = runtime_viewport_.width,
                              .height = runtime_viewport_.height,
                              },
        });
    }

    void Engine::updateWindowTitle(float dt) {
        float const smoothed_fps           = frame_timer_.smoothedFps();
        float const smoothed_frame_seconds = frame_timer_.smoothedFrameSeconds();
        if (smoothed_fps <= 0.0F || smoothed_frame_seconds <= 0.0F) {
            return;
        }

        title_update_accumulator_ += dt;
        if (title_update_accumulator_ < kTitleUpdateIntervalSeconds) {
            return;
        }

        title_update_accumulator_ = 0.0F;

        char metrics[64] = {};
        std::snprintf(
            metrics,
            sizeof(metrics),
            " | FPS %.0f | %.1f ms",
            smoothed_fps,
            smoothed_frame_seconds * 1000.0F
        );
        window_.setTitle(base_window_title_ + metrics);
    }

} // namespace delta::grfx
