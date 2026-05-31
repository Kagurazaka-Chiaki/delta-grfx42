#ifndef DELTA_GRFX_ASSET_GLTF_STATIC_MESH_COOK_HPP
#define DELTA_GRFX_ASSET_GLTF_STATIC_MESH_COOK_HPP

#include "asset/mesh/import_transform.hpp"
#include "asset/model/model_product.hpp"
#include "core/result.hpp"

#include <string>
#include <vector>

namespace delta::grfx::asset::gltf {

    class GltfDocument;

    struct GltfStaticMeshCookOptions {
        asset::mesh::StaticMeshImportTransform transform = asset::mesh::staticMeshImportTransform(
            coordinate::WorldSpaceId::DefaultWorld,
            coordinate::WorldSpaceId::DefaultWorld
        );
        std::string source_canonical_uri;
    };

    using GltfStaticMeshCookResult = core::Result<std::vector<asset::model::StaticMeshProduct>>;

    [[nodiscard]] GltfStaticMeshCookResult cookStaticMeshProductsFromGltf(
        GltfDocument const       &document,
        GltfStaticMeshCookOptions options = {}
    );

} // namespace delta::grfx::asset::gltf

#endif // DELTA_GRFX_ASSET_GLTF_STATIC_MESH_COOK_HPP
