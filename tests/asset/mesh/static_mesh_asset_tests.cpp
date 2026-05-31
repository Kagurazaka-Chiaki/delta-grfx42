#include "asset/builtin/catalog.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "core/hash.hpp"
#include "math/vector.hpp"

#include <doctest/doctest.h>

#include <string>

#include "coordinate/space.hpp"

namespace delta::grfx::asset::mesh {
    namespace {

        TEST_CASE("builtin cube static mesh asset ref points to cube") {
            StaticMeshAssetRef const static_mesh = builtinCubeStaticMeshAssetRef();

            CHECK(static_mesh.kind == StaticMeshAssetRefKind::Builtin);
            CHECK(static_mesh.builtin == BuiltinStaticMeshAssetKind::Cube);
            CHECK(static_mesh.source_space == coordinate::WorldSpaceId::DefaultWorld);
            CHECK(static_mesh.target_space == coordinate::WorldSpaceId::DefaultWorld);
            CHECK(static_mesh.asset_id.isValid());
            CHECK(static_mesh.canonical_uri == std::string{asset::builtin::kCubeMeshUri});
            CHECK(static_mesh.asset_id.value == core::hashString64(asset::builtin::kCubeMeshUri));
            CHECK(isBuiltinStaticMeshAsset(static_mesh, BuiltinStaticMeshAssetKind::Cube));
        }

        TEST_CASE("asset static mesh asset ref stores canonical uri and stable id") {
            StaticMeshAssetRef const static_mesh = assetStaticMeshAssetRef("content://models/suzanne.obj");

            CHECK(static_mesh.kind == StaticMeshAssetRefKind::Asset);
            CHECK(static_mesh.source_space == coordinate::WorldSpaceId::DefaultWorld);
            CHECK(static_mesh.target_space == coordinate::WorldSpaceId::DefaultWorld);
            CHECK(static_mesh.asset_id.isValid());
            CHECK(static_mesh.canonical_uri == "content://models/suzanne.obj");
            CHECK(static_mesh.asset_id.value == core::hashString64("content://models/suzanne.obj"));
            CHECK_FALSE(isBuiltinStaticMeshAsset(static_mesh, BuiltinStaticMeshAssetKind::Cube));
        }

        TEST_CASE("asset static mesh asset ref stores explicit space pair") {
            StaticMeshAssetRef const static_mesh = assetStaticMeshAssetRef(
                "content://models/viking_room.obj",
                coordinate::WorldSpaceId::DefaultWorld,
                coordinate::WorldSpaceId::DefaultWorld
            );

            CHECK(static_mesh.kind == StaticMeshAssetRefKind::Asset);
            CHECK(static_mesh.source_space == coordinate::WorldSpaceId::DefaultWorld);
            CHECK(static_mesh.target_space == coordinate::WorldSpaceId::DefaultWorld);
            CHECK(static_mesh.asset_id.isValid());
            CHECK(static_mesh.canonical_uri == "content://models/viking_room.obj");
            CHECK(static_mesh.asset_id.value == core::hashString64("content://models/viking_room.obj"));
        }

        TEST_CASE("static mesh asset refs distinguish space pairs") {
            StaticMeshAssetRef const identity = assetStaticMeshAssetRef(
                "content://models/viking_room.obj",
                coordinate::WorldSpaceId::DefaultWorld,
                coordinate::WorldSpaceId::DefaultWorld
            );
            StaticMeshAssetRef const transformed = assetStaticMeshAssetRef(
                "content://models/viking_room.obj",
                coordinate::WorldSpaceId::ObjYUpWorld,
                coordinate::WorldSpaceId::DefaultWorld
            );

            CHECK(identity.asset_id == transformed.asset_id);
            CHECK(identity != transformed);
        }

        TEST_CASE("builtin cube static mesh asset has valid lod and bounds") {
            StaticMeshAsset const static_mesh = makeBuiltinStaticMeshAsset(BuiltinStaticMeshAssetKind::Cube);

            CHECK(static_mesh.isValid());
            CHECK(static_mesh.lods.size() == 1U);
            CHECK(static_mesh.lods.front().mesh.isValid());
            CHECK(static_mesh.lods.front().primitives.size() == 1U);
            CHECK(static_mesh.lods.front().primitives.front().index_start == 0U);
            CHECK(static_mesh.lods.front().primitives.front().index_count == static_mesh.lods.front().mesh.indices.size());
            CHECK(static_mesh.lods.front().primitives.front().material_slot_index == 0U);
            CHECK(static_mesh.bounds.minimum == math::Vec3{-0.5F, -0.5F, -0.5F});
            CHECK(static_mesh.bounds.maximum == math::Vec3{0.5F, 0.5F, 0.5F});
        }

        TEST_CASE("static mesh asset placeholders are stable by default") {
            StaticMeshAsset const static_mesh = makeBuiltinStaticMeshAsset(BuiltinStaticMeshAssetKind::Cube);

            CHECK(static_mesh.material_slots.size() == 1U);
            CHECK(static_mesh.material_slots.front().name == "Default");
            CHECK(static_mesh.material_slots.front().default_material.name == "Default");
            CHECK_FALSE(static_mesh.collision.enabled);
        }

    } // namespace
} // namespace delta::grfx::asset::mesh
