#include "engine/application.hpp"

#include "asset/asset_server.hpp"
#include "input/input_snapshot.hpp"
#include "render/server/render_server.hpp"
#include "scene/server.hpp"
#include "scene/world.hpp"

#include <memory>
#include <utility>

#include "runtime/access.hpp"
#include "runtime/layer.hpp"

namespace delta::grfx {

    Application::Application(AppConfig config)
        : config_(config) {
    }

    Application::~Application() {
        shutdown();
    }

    core::Status Application::initialize() {
        return engine_.initialize(config_);
    }

    void Application::shutdown() {
        engine_.shutdown();
    }

    bool Application::isRunning() const {
        return engine_.isRunning();
    }

    void Application::tick() {
        engine_.tick();
    }

    core::Status Application::run() {
        if (!engine_.isInitialized()) {
            core::Status status = initialize();
            if (!core::ok(status)) {
                return status;
            }
        }

        while (isRunning()) {
            tick();
        }

        return {};
    }

    core::Status Application::run(runtime::RuntimeFrameCallback callback) {
        engine_.setFrameCallback(std::move(callback));
        return run();
    }

    bool Application::addLayer(std::unique_ptr<runtime::RuntimeLayer> layer) {
        return engine_.addLayer(std::move(layer));
    }

    runtime::RuntimeAccess &Application::runtime() noexcept {
        return engine_.runtime();
    }

    runtime::RuntimeAccess const &Application::runtime() const noexcept {
        return engine_.runtime();
    }

    asset::AssetServer &Application::assets() noexcept {
        return runtime().assets();
    }

    asset::AssetServer const &Application::assets() const noexcept {
        return runtime().assets();
    }

    scene::SceneServer &Application::scene() noexcept {
        return runtime().scene();
    }

    scene::SceneServer const &Application::scene() const noexcept {
        return runtime().scene();
    }

    scene::World &Application::world() noexcept {
        return runtime().world();
    }

    scene::World const &Application::world() const noexcept {
        return runtime().world();
    }

    render::RenderServer &Application::render() noexcept {
        return runtime().render();
    }

    render::RenderServer const &Application::render() const noexcept {
        return runtime().render();
    }

    input::InputSnapshot const &Application::input() const noexcept {
        return runtime().input();
    }

    int Application::exitCode() const {
        return engine_.exitCode();
    }

} // namespace delta::grfx
