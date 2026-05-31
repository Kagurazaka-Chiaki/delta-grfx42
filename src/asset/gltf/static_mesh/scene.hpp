#ifndef DELTA_GRFX_ASSET_GLTF_STATIC_MESH_SCENE_HPP
#define DELTA_GRFX_ASSET_GLTF_STATIC_MESH_SCENE_HPP

#include "asset/gltf/static_mesh/geometry.hpp"
#include "asset/mesh/import_transform.hpp"
#include "core/result.hpp"

namespace tinygltf {
    class Model;
}

namespace delta::grfx::asset::gltf {

    [[nodiscard]] core::Status appendGltfStaticMeshSceneGeometry(
        tinygltf::Model const                        &model,
        asset::mesh::StaticMeshImportTransform const &root_transform,
        GltfStaticMeshGeometry                       &geometry
    );

} // namespace delta::grfx::asset::gltf

#endif // DELTA_GRFX_ASSET_GLTF_STATIC_MESH_SCENE_HPP
