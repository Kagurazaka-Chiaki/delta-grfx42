#include "engine/subsystem/asset_subsystem.hpp"

#include "asset/asset_server.hpp"
#include "core/logger.hpp"
#include "core/result.hpp"

namespace delta::grfx {

    core::Status AssetSubsystem::startup(AssetSubsystemConfig const &config) {
        DELTA_GRFX_LOG_INFO("Starting asset subsystem:");
        server_.clear();
        asset::AssetMountStatus const content_mount = server_.mountScheme("content", config.content_root);
        if (!core::ok(content_mount)) {
            DELTA_GRFX_LOG_ERROR("Failed to mount content route: {}", content_mount.error().message);
            return core::fail(content_mount.error());
        }

        asset::AssetMountStatus const shader_mount = server_.mountScheme("shader", config.content_root / "shaders");
        if (!core::ok(shader_mount)) {
            DELTA_GRFX_LOG_ERROR("Failed to mount shader route: {}", shader_mount.error().message);
            server_.clear();
            return core::fail(shader_mount.error());
        }

        DELTA_GRFX_LOG_INFO("- mount content -> {}", config.content_root.string());
        DELTA_GRFX_LOG_INFO("- mount shader -> {}", (config.content_root / "shaders").string());
        return {};
    }

    void AssetSubsystem::startup() {
        core::Status const status = startup(AssetSubsystemConfig{});
        if (!core::ok(status)) {
            DELTA_GRFX_LOG_ERROR("Asset subsystem startup failed: {}", status.error().message);
        }
    }

    void AssetSubsystem::shutdown() {
        server_.clear();
    }

    asset::AssetServer &AssetSubsystem::server() noexcept {
        return server_;
    }

    asset::AssetServer const &AssetSubsystem::server() const noexcept {
        return server_;
    }

} // namespace delta::grfx
