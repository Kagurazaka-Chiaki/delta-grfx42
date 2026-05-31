#ifndef DELTA_GRFX_ASSET_MODEL_MODEL_PRODUCT_HPP
#define DELTA_GRFX_ASSET_MODEL_MODEL_PRODUCT_HPP

#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/model/model_address.hpp"
#include "asset/model/model_asset.hpp"
#include "asset/model/model_cook_plan.hpp"

#include <string>
#include <utility>
#include <vector>

namespace delta::grfx::asset::model {

    struct StaticMeshProductRef {
        std::string model_uri;
        std::string product_uri;
    };

    [[nodiscard]] inline StaticMeshProductRef firstStaticMeshProductRef(std::string model_uri) {
        std::string product_uri = model_uri + "#static_mesh[0]";
        return StaticMeshProductRef{
            .model_uri   = std::move(model_uri),
            .product_uri = std::move(product_uri),
        };
    }

    [[nodiscard]] inline bool isValid(StaticMeshProductRef const &ref) noexcept {
        return !ref.model_uri.empty() && !ref.product_uri.empty();
    }

    struct StaticMeshProduct {
        std::string                  product_uri;
        ModelAddress                 mesh_address;
        std::vector<ModelAddress>    primitive_addresses;
        asset::mesh::StaticMeshAsset asset;
    };

    struct ModelCookProducts {
        ModelAsset                     model;
        ModelCookPlan                  cook_plan;
        std::vector<StaticMeshProduct> static_meshes;
    };

} // namespace delta::grfx::asset::model

#endif // DELTA_GRFX_ASSET_MODEL_MODEL_PRODUCT_HPP
