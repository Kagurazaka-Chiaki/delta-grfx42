#ifndef DELTA_GRFX_RENDER_CACHE_IBL_CACHE_HPP
#define DELTA_GRFX_RENDER_CACHE_IBL_CACHE_HPP

#include "core/result.hpp"
#include "render/core/debug_options.hpp"
#include "render/core/render_frame_data.hpp"
#include "render/debug/frame_debug_registry.hpp"
#include "render/ibl/prepared_ibl_environment.hpp"

#include <memory>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::render {

    struct IblCacheState;

    // IblCache 持有 render-side 环境光资源缓存。
    // 它准备 background / diffuse irradiance / fallback 资源，但不把资源暴露回 editor/main side。
    class IblCache {
      public:
        IblCache();
        IblCache(IblCache const &)            = delete;
        IblCache &operator=(IblCache const &) = delete;
        IblCache(IblCache &&)                 = delete;
        IblCache &operator=(IblCache &&)      = delete;
        ~IblCache();

        [[nodiscard]] core::Status initialize(asset::AssetServer const &asset_server);
        void                       shutdown();

        [[nodiscard]] PreparedIblEnvironment prepare(
            RenderFrameData const &frame_data,
            FrameDebugRegistry    &debug_registry,
            RenderDebugOptions     debug_options,
            bool                   prepare_pbr_ibl
        );

      private:
        std::unique_ptr<IblCacheState> state_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_CACHE_IBL_CACHE_HPP
