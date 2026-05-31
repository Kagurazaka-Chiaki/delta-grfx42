#ifndef DELTA_GRFX_ASSET_MESH_STATIC_MESH_BOUNDS_HPP
#define DELTA_GRFX_ASSET_MESH_STATIC_MESH_BOUNDS_HPP

#include "asset/mesh/static_mesh_asset.hpp"

#include <optional>

namespace delta::grfx::asset {
    namespace mesh {
        class StaticMeshAssetLoader;
    }
} // namespace delta::grfx::asset

namespace delta::grfx::asset::mesh {

    [[nodiscard]] std::optional<StaticMeshBounds> resolveStaticMeshBounds(
        StaticMeshAssetLoader const &loader,
        StaticMeshAssetRef const    &static_mesh
    );

} // namespace delta::grfx::asset::mesh

#endif // DELTA_GRFX_ASSET_MESH_STATIC_MESH_BOUNDS_HPP
