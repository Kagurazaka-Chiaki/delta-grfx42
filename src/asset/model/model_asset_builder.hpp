#ifndef DELTA_GRFX_ASSET_MODEL_MODEL_ASSET_BUILDER_HPP
#define DELTA_GRFX_ASSET_MODEL_MODEL_ASSET_BUILDER_HPP

#include "asset/model/model_asset.hpp"
#include "asset/model/model_fact_graph.hpp"

namespace delta::grfx::asset::model {

    [[nodiscard]] inline ModelAsset buildModelAsset(ModelFactGraph const &graph) {
        return ModelAsset{
            .source        = graph.source,
            .default_scene = graph.default_scene,
            .scenes        = graph.scenes,
            .nodes         = graph.nodes,
            .meshes        = graph.meshes,
            .primitives    = graph.primitives,
            .materials     = graph.materials,
            .textures      = graph.textures,
            .images        = graph.images,
            .samplers      = graph.samplers,
            .provenance    = graph.provenance,
        };
    }

} // namespace delta::grfx::asset::model

#endif // DELTA_GRFX_ASSET_MODEL_MODEL_ASSET_BUILDER_HPP
