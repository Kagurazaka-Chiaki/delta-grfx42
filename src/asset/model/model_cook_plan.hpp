#ifndef DELTA_GRFX_ASSET_MODEL_MODEL_COOK_PLAN_HPP
#define DELTA_GRFX_ASSET_MODEL_MODEL_COOK_PLAN_HPP

#include "asset/model/model_address.hpp"

#include <string>
#include <vector>

namespace delta::grfx::asset::model {

    enum class ModelProductKind {
        ModelAsset,
        StaticMeshAsset,
        MaterialAsset,
        TextureAsset,
        ScenePrefabAsset,
    };

    struct ModelCookStep {
        std::string               name;
        std::vector<ModelAddress> inputs;
        std::vector<ModelAddress> outputs;
    };

    struct ModelProductDecl {
        ModelProductKind kind = ModelProductKind::ModelAsset;
        ModelAddress     address;
        std::string      canonical_uri;
    };

    // ModelCookPlan 显式记录 facts 到 cooked products 的确定性构建计划。
    struct ModelCookPlan {
        std::vector<ModelCookStep>    steps;
        std::vector<ModelProductDecl> products;
    };

} // namespace delta::grfx::asset::model

#endif // DELTA_GRFX_ASSET_MODEL_MODEL_COOK_PLAN_HPP
