#ifndef DELTA_GRFX_ASSET_MODEL_MODEL_FACT_GRAPH_HPP
#define DELTA_GRFX_ASSET_MODEL_MODEL_FACT_GRAPH_HPP

#include "asset/model/model_diagnostic.hpp"
#include "asset/model/model_fact.hpp"
#include "asset/model/model_provenance.hpp"
#include "asset/source/asset_source_id.hpp"

#include <optional>
#include <vector>

namespace delta::grfx::asset::model {

    // ModelFactGraph 是 AI-first GLB 导入的语义事实层，不是 runtime cooked asset。
    struct ModelFactGraph {
        asset::source::AssetSourceId source;
        std::optional<core::u32>     default_scene;

        std::vector<ModelSceneFact>     scenes;
        std::vector<ModelNodeFact>      nodes;
        std::vector<ModelMeshFact>      meshes;
        std::vector<ModelPrimitiveFact> primitives;
        std::vector<ModelAccessorFact>  accessors;
        std::vector<ModelMaterialFact>  materials;
        std::vector<ModelTextureFact>   textures;
        std::vector<ModelImageFact>     images;
        std::vector<ModelSamplerFact>   samplers;

        std::vector<ModelEdge>       edges;
        std::vector<ModelDiagnostic> diagnostics;
        std::vector<ModelProvenance> provenance;
    };

    [[nodiscard]] inline bool hasFatalDiagnostics(ModelFactGraph const &graph) noexcept {
        for (ModelDiagnostic const &diagnostic: graph.diagnostics) {
            if (isFatal(diagnostic)) {
                return true;
            }
        }
        return false;
    }

} // namespace delta::grfx::asset::model

#endif // DELTA_GRFX_ASSET_MODEL_MODEL_FACT_GRAPH_HPP
