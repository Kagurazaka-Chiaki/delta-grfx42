#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/mesh/static_mesh_bounds.hpp"
#include "asset/mesh/static_mesh_loader.hpp"
#include "core/result.hpp"
#include "engine/subsystem/asset_subsystem.hpp"
#include "math/vector.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <optional>

namespace delta::grfx::asset::mesh {
    namespace {

        [[nodiscard]] bool startupAssetSubsystem(AssetSubsystem &asset_subsystem) {
            core::Status const status =
                asset_subsystem.startup(AssetSubsystemConfig{.content_root = std::filesystem::path{DELTA_GRFX_CONTENT_DIR}});
            CHECK(core::ok(status));
            return core::ok(status);
        }

        TEST_CASE("static mesh bounds query returns builtin cube bounds") {
            asset::AssetServer const    asset_server;
            StaticMeshAssetLoader const loader{asset_server};

            std::optional<StaticMeshBounds> const bounds =
                resolveStaticMeshBounds(loader, builtinCubeStaticMeshAssetRef());

            CHECK(bounds.has_value());
            if (bounds.has_value()) {
                CHECK(bounds->minimum == math::Vec3{-0.5F, -0.5F, -0.5F});
                CHECK(bounds->maximum == math::Vec3{0.5F, 0.5F, 0.5F});
            }
        }

        TEST_CASE("static mesh bounds query loads OBJ asset bounds") {
            AssetSubsystem asset_subsystem;
            if (!startupAssetSubsystem(asset_subsystem)) {
                return;
            }
            StaticMeshAssetLoader const loader{asset_subsystem.server()};

            std::optional<StaticMeshBounds> const bounds =
                resolveStaticMeshBounds(loader, assetStaticMeshAssetRef("content://models/suzanne.obj"));

            CHECK(bounds.has_value());
            if (bounds.has_value()) {
                CHECK(bounds->isValid());
            }

            asset_subsystem.shutdown();
        }

        TEST_CASE("static mesh bounds query rejects missing or unsupported assets") {
            AssetSubsystem asset_subsystem;
            if (!startupAssetSubsystem(asset_subsystem)) {
                return;
            }
            StaticMeshAssetLoader const loader{asset_subsystem.server()};

            CHECK_FALSE(resolveStaticMeshBounds(
                            loader,
                            assetStaticMeshAssetRef("content://models/missing.obj")
            )
                            .has_value());
            CHECK_FALSE(resolveStaticMeshBounds(
                            loader,
                            assetStaticMeshAssetRef("content://textures/checkerboard.png")
            )
                            .has_value());

            asset_subsystem.shutdown();
        }

    } // namespace
} // namespace delta::grfx::asset::mesh
