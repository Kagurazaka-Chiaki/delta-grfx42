#include "asset/asset_server.hpp"
#include "asset/builtin/catalog.hpp"
#include "asset/mesh/import_transform.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/mesh/static_mesh_loader.hpp"
#include "core/result.hpp"
#include "engine/subsystem/asset_subsystem.hpp"
#include "math/scalar/scalar.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <string>

#include "coordinate/space.hpp"
#include "coordinate/texture.hpp"

namespace {

    void checkLoadedStaticMesh(delta::grfx::asset::mesh::StaticMeshAssetLoadResult const &result) {
        CHECK(delta::grfx::core::ok(result));
        if (!delta::grfx::core::ok(result)) {
            return;
        }
        CHECK(result->asset.isValid());
        CHECK(result->asset.lods.size() == 1U);
        CHECK(!result->asset.lods.front().mesh.vertices.empty());
        CHECK(!result->asset.lods.front().mesh.indices.empty());
        CHECK(result->asset.lods.front().mesh.indices.size() % 3U == 0U);
        CHECK(result->asset.bounds.isValid());
        CHECK_FALSE(result->asset.material_slots.empty());
        CHECK_FALSE(result->asset.material_slots.front().name.empty());
        CHECK(result->asset.material_slots.front().default_material.name == result->asset.material_slots.front().name);
        CHECK(result->asset.lods.front().primitives.size() == 1U);
        CHECK(result->asset.lods.front().primitives.front().index_start == 0U);
        CHECK(result->asset.lods.front().primitives.front().index_count == result->asset.lods.front().mesh.indices.size());
        CHECK(result->asset.lods.front().primitives.front().material_slot_index < result->asset.material_slots.size());
    }

    [[nodiscard]] bool startupAssetSubsystem(delta::grfx::AssetSubsystem &asset) {
        delta::grfx::core::Status const status =
            asset.startup(delta::grfx::AssetSubsystemConfig{.content_root = std::filesystem::path{DELTA_GRFX_CONTENT_DIR}});
        CHECK(delta::grfx::core::ok(status));
        return delta::grfx::core::ok(status);
    }

} // namespace

TEST_CASE("AssetSubsystem loads OBJ static mesh assets from content route") {
    delta::grfx::AssetSubsystem asset;
    if (!startupAssetSubsystem(asset)) {
        return;
    }

    delta::grfx::asset::mesh::StaticMeshAssetLoader const     loader{asset.server()};
    delta::grfx::asset::mesh::StaticMeshAssetLoadResult const suzanne =
        loader.load("content://models/suzanne.obj");
    delta::grfx::asset::mesh::StaticMeshAssetLoadResult const teapot =
        loader.load("content://models/teapot.obj");

    checkLoadedStaticMesh(suzanne);
    CHECK(suzanne->uri.canonical_uri == "content://models/suzanne.obj");
    checkLoadedStaticMesh(teapot);
    CHECK(teapot->uri.canonical_uri == "content://models/teapot.obj");

    asset.shutdown();
}

TEST_CASE("StaticMeshAssetLoader loads builtin cube through virtual provider") {
    delta::grfx::asset::AssetServer                       server;
    delta::grfx::asset::mesh::StaticMeshAssetLoader const loader{server};

    delta::grfx::asset::mesh::StaticMeshAssetLoadResult const result =
        loader.load(delta::grfx::asset::builtin::kCubeMeshUri);

    checkLoadedStaticMesh(result);
    if (!delta::grfx::core::ok(result)) {
        return;
    }
    CHECK(result->uri.canonical_uri == std::string{delta::grfx::asset::builtin::kCubeMeshUri});
    CHECK(result->resolved_path.empty());
}

TEST_CASE("AssetSubsystem loads OBJ assets without implicit coordinate transform") {
    delta::grfx::AssetSubsystem asset;
    if (!startupAssetSubsystem(asset)) {
        return;
    }

    delta::grfx::asset::mesh::StaticMeshAssetLoader const     loader{asset.server()};
    delta::grfx::asset::mesh::StaticMeshAssetLoadResult const default_load =
        loader.load("content://models/teapot.obj");
    delta::grfx::asset::mesh::StaticMeshAssetLoadOptions      identity_options{};
    delta::grfx::asset::mesh::StaticMeshAssetLoadResult const identity = loader.load(
        "content://models/teapot.obj",
        identity_options
    );

    checkLoadedStaticMesh(default_load);
    checkLoadedStaticMesh(identity);
    CHECK(delta::grfx::math::isNearlyEqual(default_load->asset.bounds.minimum, identity->asset.bounds.minimum));
    CHECK(delta::grfx::math::isNearlyEqual(default_load->asset.bounds.maximum, identity->asset.bounds.maximum));

    asset.shutdown();
}

TEST_CASE("AssetSubsystem loads static mesh asset refs with source and target spaces") {
    delta::grfx::AssetSubsystem asset;
    if (!startupAssetSubsystem(asset)) {
        return;
    }

    delta::grfx::asset::mesh::StaticMeshAssetRef const identity_ref = delta::grfx::asset::mesh::assetStaticMeshAssetRef(
        "content://models/teapot.obj",
        delta::grfx::coordinate::WorldSpaceId::DefaultWorld,
        delta::grfx::coordinate::WorldSpaceId::DefaultWorld
    );
    delta::grfx::asset::mesh::StaticMeshAssetRef const transformed_ref = delta::grfx::asset::mesh::assetStaticMeshAssetRef(
        "content://models/teapot.obj",
        delta::grfx::coordinate::WorldSpaceId::ObjYUpWorld,
        delta::grfx::coordinate::WorldSpaceId::DefaultWorld
    );

    delta::grfx::asset::mesh::StaticMeshAssetLoader const     loader{asset.server()};
    delta::grfx::asset::mesh::StaticMeshAssetLoadResult const identity    = loader.load(identity_ref);
    delta::grfx::asset::mesh::StaticMeshAssetLoadResult const transformed = loader.load(transformed_ref);

    checkLoadedStaticMesh(identity);
    checkLoadedStaticMesh(transformed);
    CHECK(delta::grfx::math::isNearlyEqual(transformed->asset.bounds.minimum.z, identity->asset.bounds.minimum.y));
    CHECK(delta::grfx::math::isNearlyEqual(transformed->asset.bounds.maximum.z, identity->asset.bounds.maximum.y));
    CHECK(delta::grfx::math::isNearlyEqual(transformed->asset.bounds.minimum.y, -identity->asset.bounds.maximum.z));
    CHECK(delta::grfx::math::isNearlyEqual(transformed->asset.bounds.maximum.y, -identity->asset.bounds.minimum.z));

    asset.shutdown();
}

TEST_CASE("StaticMeshAssetLoader reports static mesh load failures") {
    delta::grfx::AssetSubsystem asset;
    if (!startupAssetSubsystem(asset)) {
        return;
    }

    delta::grfx::asset::mesh::StaticMeshAssetLoader const     loader{asset.server()};
    delta::grfx::asset::mesh::StaticMeshAssetLoadResult const invalid =
        loader.load("content://../models/suzanne.obj");
    delta::grfx::asset::mesh::StaticMeshAssetLoadResult const missing =
        loader.load("content://models/missing.obj");
    delta::grfx::asset::mesh::StaticMeshAssetLoadResult const unsupported_gltf =
        loader.load("content://models/Box.gltf");
    delta::grfx::asset::mesh::StaticMeshAssetLoadResult const unsupported_glb =
        loader.load("content://models/Box.glb");
    delta::grfx::asset::mesh::StaticMeshAssetLoadResult const unsupported_texture =
        loader.load("content://textures/checkerboard.png");

    CHECK_FALSE(delta::grfx::core::ok(invalid));
    if (!delta::grfx::core::ok(invalid)) {
        CHECK(invalid.error().code == delta::grfx::core::ErrorCode::InvalidArgument);
        CHECK(!invalid.error().message.empty());
    }
    CHECK_FALSE(delta::grfx::core::ok(missing));
    if (!delta::grfx::core::ok(missing)) {
        CHECK(missing.error().code == delta::grfx::core::ErrorCode::FileNotFound);
        CHECK(!missing.error().message.empty());
    }
    CHECK_FALSE(delta::grfx::core::ok(unsupported_gltf));
    if (!delta::grfx::core::ok(unsupported_gltf)) {
        CHECK(unsupported_gltf.error().code == delta::grfx::core::ErrorCode::UnsupportedFormat);
        CHECK(!unsupported_gltf.error().message.empty());
    }
    CHECK_FALSE(delta::grfx::core::ok(unsupported_glb));
    if (!delta::grfx::core::ok(unsupported_glb)) {
        CHECK(unsupported_glb.error().code == delta::grfx::core::ErrorCode::UnsupportedFormat);
        CHECK(!unsupported_glb.error().message.empty());
    }
    CHECK_FALSE(delta::grfx::core::ok(unsupported_texture));
    if (!delta::grfx::core::ok(unsupported_texture)) {
        CHECK(unsupported_texture.error().code == delta::grfx::core::ErrorCode::UnsupportedFormat);
        CHECK(!unsupported_texture.error().message.empty());
    }

    asset.shutdown();
}
