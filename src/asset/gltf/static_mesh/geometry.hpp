#ifndef DELTA_GRFX_ASSET_GLTF_STATIC_MESH_GEOMETRY_HPP
#define DELTA_GRFX_ASSET_GLTF_STATIC_MESH_GEOMETRY_HPP

#include "asset/mesh/import_transform.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "core/result.hpp"
#include "mesh/mesh_data.hpp"

#include <optional>
#include <vector>

namespace tinygltf {
    class Model;
    struct Primitive;
} // namespace tinygltf

namespace delta::grfx::asset::gltf {

    struct GltfStaticMeshGeometry {
        delta::grfx::mesh::MeshData                      mesh_data;
        std::vector<bool>                                missing_normals;
        std::vector<asset::mesh::StaticMeshPrimitive>    primitives;
        std::vector<asset::mesh::StaticMeshMaterialSlot> material_slots;
        std::optional<core::usize>                       default_slot_index;
        asset::mesh::StaticMeshBounds                    bounds{};
        bool                                             has_bounds = false;
    };

    void generateGltfStaticMeshMissingNormals(GltfStaticMeshGeometry &geometry);

    [[nodiscard]] core::Status appendGltfStaticMeshPrimitiveGeometry(
        tinygltf::Model const                        &model,
        tinygltf::Primitive const                    &primitive,
        asset::mesh::StaticMeshImportTransform const &transform,
        GltfStaticMeshGeometry                       &geometry
    );

    [[nodiscard]] core::Status appendGltfStaticMeshMeshGeometry(
        tinygltf::Model const                        &model,
        int                                           mesh_index,
        asset::mesh::StaticMeshImportTransform const &transform,
        GltfStaticMeshGeometry                       &geometry
    );

} // namespace delta::grfx::asset::gltf

#endif // DELTA_GRFX_ASSET_GLTF_STATIC_MESH_GEOMETRY_HPP
