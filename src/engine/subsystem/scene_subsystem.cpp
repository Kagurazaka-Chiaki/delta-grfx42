#include "engine/subsystem/scene_subsystem.hpp"

#include "core/logger.hpp"
#include "scene/server.hpp"
#include "scene/world.hpp"

#include "feature/builtin.hpp"
#include "feature/camera/world_camera.hpp"

namespace delta::grfx {

    SceneSubsystem::SceneSubsystem()
        : server_(world_, feature::builtinFeatureCatalog().sceneComponentRegistry()) {
    }

    void SceneSubsystem::startup(AssetSubsystem &asset) {
        DELTA_GRFX_LOG_INFO("Starting scene subsystem.");
        asset_ = &asset;
        server_.world().reset();
        (void) scene::ensureMainCamera(server_.world());
    }

    void SceneSubsystem::shutdown() {
        asset_ = nullptr;
    }

    void SceneSubsystem::update(float) {
    }

    scene::SceneServer const &SceneSubsystem::server() const noexcept {
        return server_;
    }

    scene::SceneServer &SceneSubsystem::server() noexcept {
        return server_;
    }

    scene::World const &SceneSubsystem::world() const {
        return server_.world();
    }

    scene::World &SceneSubsystem::world() {
        return server_.world();
    }

} // namespace delta::grfx
