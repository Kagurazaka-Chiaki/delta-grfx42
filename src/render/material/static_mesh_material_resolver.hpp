#ifndef DELTA_GRFX_RENDER_MATERIAL_STATIC_MESH_MATERIAL_RESOLVER_HPP
#define DELTA_GRFX_RENDER_MATERIAL_STATIC_MESH_MATERIAL_RESOLVER_HPP

#include "asset/material/material_asset.hpp"
#include "asset/reload_tracker.hpp"
#include "render/resource/material.hpp"

#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::render {

    // StaticMeshMaterialResolver 负责把 material asset ref 解析成本次绘制实际使用的材质描述。
    class StaticMeshMaterialResolver {
      public:
        void initialize(asset::AssetServer const &asset_server) noexcept;
        void shutdown();

        void setOverride(std::string canonical_uri, MaterialDesc const &desc);
        void clearOverride(std::string_view canonical_uri);

        [[nodiscard]] MaterialDesc resolve(asset::material::MaterialAssetRef const &material);

      private:
        struct MaterialCacheEntry {
            MaterialDesc              desc;
            asset::AssetReloadTracker reload_tracker;
            bool                      reload_failure_logged = false;
        };

        asset::AssetServer const                           *asset_server_ = nullptr;
        std::unordered_map<std::string, MaterialCacheEntry> material_cache_;
        std::unordered_map<std::string, MaterialDesc>       material_overrides_;
        std::unordered_set<std::string>                     failed_material_cache_keys_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_MATERIAL_STATIC_MESH_MATERIAL_RESOLVER_HPP
