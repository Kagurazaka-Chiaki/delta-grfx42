#ifndef DELTA_GRFX_ASSET_GLTF_GLTF_FACT_IMPORTER_HPP
#define DELTA_GRFX_ASSET_GLTF_GLTF_FACT_IMPORTER_HPP

#include "asset/gltf/gltf_document.hpp"
#include "asset/model/model_fact_graph.hpp"
#include "core/result.hpp"

namespace delta::grfx::asset::gltf {

    using GltfFactImportResult = core::Result<asset::model::ModelFactGraph>;

    [[nodiscard]] GltfFactImportResult importGltfFacts(GltfDocument const &document);

} // namespace delta::grfx::asset::gltf

#endif // DELTA_GRFX_ASSET_GLTF_GLTF_FACT_IMPORTER_HPP
