#ifndef DELTA_GRFX_ASSET_GLTF_STATIC_MESH_MATERIAL_HPP
#define DELTA_GRFX_ASSET_GLTF_STATIC_MESH_MATERIAL_HPP

#include "asset/material/material_asset.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "core/result.hpp"
#include "core/types.hpp"

#include <optional>
#include <string>
#include <vector>

namespace tinygltf {
    class Model;
}

namespace delta::grfx::asset::gltf {

    using GltfStaticMeshMaterialSlotsResult = core::Result<std::vector<asset::mesh::StaticMeshMaterialSlot>>;

    [[nodiscard]] asset::material::MaterialAsset makeDefaultGltfStaticMeshMaterial(std::string name = "Default");

    [[nodiscard]] GltfStaticMeshMaterialSlotsResult cookGltfStaticMeshMaterialSlots(
        tinygltf::Model const &model,
        std::string const     &source_canonical_uri
    );

    [[nodiscard]] core::Result<core::usize> resolveGltfStaticMeshMaterialSlotIndex(
        int                                               material_id,
        core::usize                                       material_count,
        std::vector<asset::mesh::StaticMeshMaterialSlot> &slots,
        std::optional<core::usize>                       &default_slot_index
    );

} // namespace delta::grfx::asset::gltf

#endif // DELTA_GRFX_ASSET_GLTF_STATIC_MESH_MATERIAL_HPP
