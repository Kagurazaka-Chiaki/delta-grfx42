#ifndef DELTA_GRFX_RENDER_CACHE_STATIC_MESH_GPU_CACHE_HPP
#define DELTA_GRFX_RENDER_CACHE_STATIC_MESH_GPU_CACHE_HPP

#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/model/model_product.hpp"
#include "core/result.hpp"
#include "render/item/static_mesh_item.hpp"
#include "render/resource/gpu_mesh.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::asset::model {
    class ModelProductCache;
}

namespace delta::grfx::render {

    struct StaticMeshGpuCacheEntry {
        GpuMesh                                          mesh;
        std::vector<asset::mesh::StaticMeshPrimitive>    primitives;
        std::vector<asset::mesh::StaticMeshMaterialSlot> material_slots;
    };

    // StaticMeshGpuCache 持有 static mesh draw 所需的 GPU buffer。
    class StaticMeshGpuCache {
      public:
        void initialize(
            asset::AssetServer const        &asset_server,
            asset::model::ModelProductCache &model_product_cache
        ) noexcept;
        void shutdown();

        // 返回 cache 内部持有的借用指针；nullptr 表示无法解析或上传。
        [[nodiscard]] StaticMeshGpuCacheEntry *resolve(StaticMeshRenderItem const &item);
        [[nodiscard]] StaticMeshGpuCacheEntry *resolve(asset::mesh::StaticMeshAssetRef const &static_mesh);
        [[nodiscard]] StaticMeshGpuCacheEntry *resolve(asset::model::StaticMeshProductRef const &product);

      private:
        [[nodiscard]] core::Status upload(
            asset::mesh::StaticMeshAsset const &asset,
            StaticMeshGpuCacheEntry            &gpu_mesh
        );

        asset::AssetServer const                                                 *asset_server_        = nullptr;
        asset::model::ModelProductCache                                          *model_product_cache_ = nullptr;
        std::unordered_map<std::string, std::unique_ptr<StaticMeshGpuCacheEntry>> mesh_cache_;
        std::unordered_set<std::string>                                           failed_mesh_cache_keys_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_CACHE_STATIC_MESH_GPU_CACHE_HPP
