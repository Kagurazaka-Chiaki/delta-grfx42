#ifndef DELTA_GRFX_ASSET_MESH_STATIC_MESH_ASSET_HPP
#define DELTA_GRFX_ASSET_MESH_STATIC_MESH_ASSET_HPP

#include "asset/asset_id.hpp"
#include "asset/builtin/catalog.hpp"
#include "asset/material/material_asset.hpp"
#include "core/hash.hpp"
#include "core/types.hpp"
#include "math/vector.hpp"
#include "mesh/builtins.hpp"
#include "mesh/mesh_data.hpp"

#include <string>
#include <utility>
#include <vector>

#include "coordinate/space.hpp"

namespace delta::grfx::asset::mesh {

    // StaticMeshAsset 表达可复用静态网格资产；它不是场景实例，也不拥有 GPU buffer。
    enum class BuiltinStaticMeshAssetKind {
        Cube,
    };

    enum class StaticMeshAssetRefKind {
        Builtin,
        Asset,
    };

    struct StaticMeshAssetRef {
        StaticMeshAssetRefKind     kind         = StaticMeshAssetRefKind::Builtin;
        BuiltinStaticMeshAssetKind builtin      = BuiltinStaticMeshAssetKind::Cube;
        coordinate::WorldSpaceId   source_space = coordinate::WorldSpaceId::DefaultWorld;
        coordinate::WorldSpaceId   target_space = coordinate::WorldSpaceId::DefaultWorld;
        AssetId                    asset_id{};
        std::string                canonical_uri;
    };

    [[nodiscard]] inline bool operator==(StaticMeshAssetRef const &lhs, StaticMeshAssetRef const &rhs) {
        return lhs.kind == rhs.kind && lhs.builtin == rhs.builtin && lhs.source_space == rhs.source_space &&
               lhs.target_space == rhs.target_space &&
               lhs.asset_id == rhs.asset_id && lhs.canonical_uri == rhs.canonical_uri;
    }

    [[nodiscard]] inline StaticMeshAssetRef builtinCubeStaticMeshAssetRef() {
        return {
            .kind          = StaticMeshAssetRefKind::Builtin,
            .builtin       = BuiltinStaticMeshAssetKind::Cube,
            .source_space  = coordinate::WorldSpaceId::DefaultWorld,
            .target_space  = coordinate::WorldSpaceId::DefaultWorld,
            .asset_id      = AssetId{core::hashString64(asset::builtin::kCubeMeshUri)},
            .canonical_uri = std::string{asset::builtin::kCubeMeshUri},
        };
    }

    [[nodiscard]] inline StaticMeshAssetRef assetStaticMeshAssetRef(
        std::string              canonical_uri,
        AssetId                  asset_id,
        coordinate::WorldSpaceId source_space,
        coordinate::WorldSpaceId target_space
    ) {
        return {
            .kind          = StaticMeshAssetRefKind::Asset,
            .builtin       = BuiltinStaticMeshAssetKind::Cube,
            .source_space  = source_space,
            .target_space  = target_space,
            .asset_id      = asset_id,
            .canonical_uri = std::move(canonical_uri),
        };
    }

    [[nodiscard]] inline StaticMeshAssetRef assetStaticMeshAssetRef(
        std::string              canonical_uri,
        coordinate::WorldSpaceId source_space,
        coordinate::WorldSpaceId target_space
    ) {
        AssetId const asset_id{core::hashString64(canonical_uri)};
        return assetStaticMeshAssetRef(std::move(canonical_uri), asset_id, source_space, target_space);
    }

    [[nodiscard]] inline StaticMeshAssetRef assetStaticMeshAssetRef(std::string canonical_uri, AssetId asset_id) {
        return assetStaticMeshAssetRef(
            std::move(canonical_uri),
            asset_id,
            coordinate::WorldSpaceId::DefaultWorld,
            coordinate::WorldSpaceId::DefaultWorld
        );
    }

    [[nodiscard]] inline StaticMeshAssetRef assetStaticMeshAssetRef(std::string canonical_uri) {
        return assetStaticMeshAssetRef(
            std::move(canonical_uri),
            coordinate::WorldSpaceId::DefaultWorld,
            coordinate::WorldSpaceId::DefaultWorld
        );
    }

    [[nodiscard]] inline bool isBuiltinStaticMeshAsset(
        StaticMeshAssetRef const  &static_mesh,
        BuiltinStaticMeshAssetKind builtin
    ) {
        return static_mesh.kind == StaticMeshAssetRefKind::Builtin && static_mesh.builtin == builtin;
    }

    struct StaticMeshBounds {
        math::Vec3 minimum{};
        math::Vec3 maximum{};

        [[nodiscard]] bool isValid() const noexcept {
            return minimum.x <= maximum.x && minimum.y <= maximum.y && minimum.z <= maximum.z;
        }
    };

    struct StaticMeshPrimitive {
        core::usize index_start         = 0;
        core::usize index_count         = 0;
        core::usize material_slot_index = 0;

        [[nodiscard]] bool isValid(core::usize total_index_count, core::usize material_slot_count) const noexcept {
            return index_count > 0 && index_count % 3U == 0U && index_start <= total_index_count &&
                   index_count <= total_index_count - index_start && material_slot_index < material_slot_count;
        }
    };

    struct StaticMeshMaterialSlot {
        std::string                    name;
        asset::material::MaterialAsset default_material;
    };

    struct StaticMeshAssetLod {
        delta::grfx::mesh::MeshData      mesh;
        std::vector<StaticMeshPrimitive> primitives;
    };

    struct StaticMeshCollision {
        bool enabled = false;
    };

    struct StaticMeshAsset {
        std::vector<StaticMeshAssetLod>     lods;
        StaticMeshBounds                    bounds;
        std::vector<StaticMeshMaterialSlot> material_slots;
        StaticMeshCollision                 collision;

        [[nodiscard]] bool isValid() const noexcept {
            if (lods.empty() || material_slots.empty() || !bounds.isValid()) {
                return false;
            }

            for (StaticMeshAssetLod const &lod: lods) {
                if (!lod.mesh.isValid() || lod.primitives.empty()) {
                    return false;
                }
                for (StaticMeshPrimitive const &primitive: lod.primitives) {
                    if (!primitive.isValid(lod.mesh.indices.size(), material_slots.size())) {
                        return false;
                    }
                }
            }

            return true;
        }
    };

    [[nodiscard]] inline StaticMeshAsset makeBuiltinStaticMeshAsset(BuiltinStaticMeshAssetKind kind) {
        switch (kind) {
            case BuiltinStaticMeshAssetKind::Cube:
                break;
        }

        StaticMeshAsset             asset{};
        delta::grfx::mesh::MeshData mesh_data{
            delta::grfx::mesh::builtinMeshData(delta::grfx::mesh::BuiltinMeshKind::Cube)
        };
        core::usize const index_count = mesh_data.indices.size();
        asset.lods.push_back(StaticMeshAssetLod{
            .mesh       = std::move(mesh_data),
            .primitives = {StaticMeshPrimitive{.index_start = 0, .index_count = index_count, .material_slot_index = 0}},
        });
        asset.bounds = StaticMeshBounds{
            .minimum = {-0.5F, -0.5F, -0.5F},
            .maximum = { 0.5F,  0.5F,  0.5F},
        };
        asset.material_slots.push_back(StaticMeshMaterialSlot{
            .name             = "Default",
            .default_material = asset::material::makeBuiltinMaterialAsset(asset::material::BuiltinMaterialAssetKind::Default),
        });
        return asset;
    }

} // namespace delta::grfx::asset::mesh

#endif // DELTA_GRFX_ASSET_MESH_STATIC_MESH_ASSET_HPP
