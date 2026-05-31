#ifndef DELTA_GRFX_ASSET_MODEL_MODEL_PRODUCT_CACHE_HPP
#define DELTA_GRFX_ASSET_MODEL_MODEL_PRODUCT_CACHE_HPP

#include "asset/model/model_asset.hpp"
#include "asset/model/model_product.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::asset::model {

    // ModelProductCache 是 GLB/source model 到 runtime products 的懒 cook 缓存。
    class ModelProductCache {
      public:
        void initialize(asset::AssetServer const &asset_server) noexcept;
        void shutdown();

        [[nodiscard]] ModelCookProducts const *resolveModel(ModelAssetRef const &model);
        [[nodiscard]] StaticMeshProduct const *resolveStaticMeshProduct(StaticMeshProductRef const &ref);

      private:
        [[nodiscard]] ModelCookProducts *loadModelProducts(ModelAssetRef const &model);

        asset::AssetServer const                                           *asset_server_ = nullptr;
        std::unordered_map<std::string, std::unique_ptr<ModelCookProducts>> products_;
        std::unordered_set<std::string>                                     failed_models_;
    };

} // namespace delta::grfx::asset::model

#endif // DELTA_GRFX_ASSET_MODEL_MODEL_PRODUCT_CACHE_HPP
