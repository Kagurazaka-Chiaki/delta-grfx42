#ifndef DELTA_GRFX_RENDER_CACHE_STATIC_MESH_TEXTURE_CACHE_HPP
#define DELTA_GRFX_RENDER_CACHE_STATIC_MESH_TEXTURE_CACHE_HPP

#include "render/resource/material.hpp"
#include "rhi/texture.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::render {

    // StaticMeshTextureCache 持有 static mesh material 引用的纹理资源。
    class StaticMeshTextureCache {
      public:
        void initialize(asset::AssetServer const &asset_server) noexcept;
        void shutdown();

        [[nodiscard]] rhi::Texture2D *resolveBaseColorTexture(MaterialDesc const &material);
        [[nodiscard]] rhi::Texture2D *resolveMetallicRoughnessTexture(MaterialDesc const &material);
        [[nodiscard]] rhi::Texture2D *resolveNormalTexture(MaterialDesc const &material);
        [[nodiscard]] rhi::Texture2D *resolveOcclusionTexture(MaterialDesc const &material);
        [[nodiscard]] rhi::Texture2D *resolveEmissiveTexture(MaterialDesc const &material);

      private:
        [[nodiscard]] rhi::Texture2D *resolveTexture(
            asset::texture::TextureAssetRef const &texture_ref,
            rhi::TextureFormat                     texture_format,
            std::string_view                       usage_name
        );

        asset::AssetServer const                                        *asset_server_ = nullptr;
        std::unordered_map<std::string, std::unique_ptr<rhi::Texture2D>> texture_cache_;
        std::unordered_set<std::string>                                  failed_texture_cache_keys_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_CACHE_STATIC_MESH_TEXTURE_CACHE_HPP
