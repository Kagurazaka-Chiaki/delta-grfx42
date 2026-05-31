#ifndef DELTA_GRFX_ASSET_MODEL_MODEL_ASSET_HPP
#define DELTA_GRFX_ASSET_MODEL_MODEL_ASSET_HPP

#include "asset/asset_id.hpp"
#include "asset/model/model_fact.hpp"
#include "asset/model/model_provenance.hpp"
#include "asset/source/asset_source_id.hpp"
#include "core/hash.hpp"
#include "core/types.hpp"

#include <optional>
#include <string>
#include <vector>

namespace delta::grfx::asset::model {

    struct ModelAssetRef {
        AssetId     asset_id{};
        std::string canonical_uri;
    };

    [[nodiscard]] inline bool operator==(ModelAssetRef const &lhs, ModelAssetRef const &rhs) noexcept {
        return lhs.asset_id == rhs.asset_id && lhs.canonical_uri == rhs.canonical_uri;
    }

    [[nodiscard]] inline ModelAssetRef assetModelAssetRef(std::string canonical_uri, AssetId asset_id) {
        return ModelAssetRef{
            .asset_id      = asset_id,
            .canonical_uri = std::move(canonical_uri),
        };
    }

    [[nodiscard]] inline ModelAssetRef assetModelAssetRef(std::string canonical_uri) {
        AssetId const asset_id{core::hashString64(canonical_uri)};
        return assetModelAssetRef(std::move(canonical_uri), asset_id);
    }

    struct ModelAsset {
        asset::source::AssetSourceId source;
        std::optional<core::u32>     default_scene;

        std::vector<ModelSceneFact>     scenes;
        std::vector<ModelNodeFact>      nodes;
        std::vector<ModelMeshFact>      meshes;
        std::vector<ModelPrimitiveFact> primitives;
        std::vector<ModelMaterialFact>  materials;
        std::vector<ModelTextureFact>   textures;
        std::vector<ModelImageFact>     images;
        std::vector<ModelSamplerFact>   samplers;
        std::vector<ModelProvenance>    provenance;
    };

    [[nodiscard]] inline bool isValid(ModelAsset const &asset) noexcept {
        return asset.source.stable_id != 0 && !asset.scenes.empty() && !asset.nodes.empty();
    }

} // namespace delta::grfx::asset::model

#endif // DELTA_GRFX_ASSET_MODEL_MODEL_ASSET_HPP
