#include "asset/mesh/static_mesh_bounds.hpp"

#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/mesh/static_mesh_loader.hpp"
#include "core/result.hpp"

#include <optional>

namespace delta::grfx::asset::mesh {

    std::optional<StaticMeshBounds> resolveStaticMeshBounds(
        StaticMeshAssetLoader const &loader,
        StaticMeshAssetRef const    &static_mesh
    ) {
        if (isBuiltinStaticMeshAsset(static_mesh, BuiltinStaticMeshAssetKind::Cube)) {
            return makeBuiltinStaticMeshAsset(BuiltinStaticMeshAssetKind::Cube).bounds;
        }

        if (static_mesh.kind != StaticMeshAssetRefKind::Asset) {
            return std::nullopt;
        }

        StaticMeshAssetLoadResult const load_result = loader.load(static_mesh);
        if (!core::ok(load_result) || !load_result->asset.bounds.isValid()) {
            return std::nullopt;
        }

        return load_result->asset.bounds;
    }

} // namespace delta::grfx::asset::mesh
