#ifndef DELTA_GRFX_ENGINE_SUBSYSTEM_ASSET_SUBSYSTEM_HPP
#define DELTA_GRFX_ENGINE_SUBSYSTEM_ASSET_SUBSYSTEM_HPP

#include "asset/asset_server.hpp"
#include "core/result.hpp"
#include "engine/subsystem.hpp"

#include <filesystem>

namespace delta::grfx {

    [[nodiscard]] inline std::filesystem::path defaultContentRoot() {
#ifdef DELTA_GRFX_CONTENT_DIR
        return std::filesystem::path{DELTA_GRFX_CONTENT_DIR};
#else
        return std::filesystem::path{"content"};
#endif
    }

    struct AssetSubsystemConfig {
        std::filesystem::path content_root = defaultContentRoot();
    };

    // AssetSubsystem 是 asset 能力的生命周期边界。
    // 资源 URI 解析、挂载和读取的权威职责委托给 AssetServer。
    class AssetSubsystem : public Subsystem {
      public:
        [[nodiscard]] core::Status startup(AssetSubsystemConfig const &config);
        void                       startup() override;
        void                       shutdown() override;

        [[nodiscard]] asset::AssetServer       &server() noexcept;
        [[nodiscard]] asset::AssetServer const &server() const noexcept;

      private:
        asset::AssetServer server_;
    };

} // namespace delta::grfx

#endif // DELTA_GRFX_ENGINE_SUBSYSTEM_ASSET_SUBSYSTEM_HPP
