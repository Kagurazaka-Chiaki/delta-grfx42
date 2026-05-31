#ifndef DELTA_GRFX_RENDER_CACHE_IBL_CACHE_HPP
#define DELTA_GRFX_RENDER_CACHE_IBL_CACHE_HPP

#include "core/result.hpp"
#include "render/core/render_frame_data.hpp"
#include "render/debug/frame_debug_registry.hpp"
#include "render/ibl/prepared_ibl_environment.hpp"
#include "rhi/texture.hpp"

#include <string>
#include <unordered_set>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::render {

    // IblCache 持有 render-side 环境光资源缓存。
    // 它准备 background / diffuse irradiance / fallback 资源，但不把资源暴露回 editor/main side。
    class IblCache {
      public:
        [[nodiscard]] core::Status initialize(asset::AssetServer const &asset_server);
        void                       shutdown();

        [[nodiscard]] PreparedIblEnvironment prepare(
            RenderFrameData const &frame_data,
            FrameDebugRegistry    &debug_registry
        );

      private:
        [[nodiscard]] bool prepareSkyboxCubemaps(SkyboxRenderItem const &skybox);
        void               registerDebugResources(FrameDebugRegistry &debug_registry, bool include_skybox_resources) const;

        asset::AssetServer const       *asset_server_ = nullptr;
        rhi::TextureCube                fallback_black_cubemap_;
        rhi::Texture2D                  fallback_brdf_lut_;
        rhi::Texture2D                  specular_brdf_lut_;
        rhi::TextureCube                background_cubemap_;
        rhi::TextureCube                diffuse_irradiance_cubemap_;
        rhi::TextureCube                specular_prefiltered_cubemap_;
        std::string                     active_skybox_cache_key_;
        std::unordered_set<std::string> failed_skybox_cache_keys_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_CACHE_IBL_CACHE_HPP
