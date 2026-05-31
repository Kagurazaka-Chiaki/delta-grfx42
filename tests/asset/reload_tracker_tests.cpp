#include "asset/asset_server.hpp"
#include "asset/builtin/catalog.hpp"
#include "asset/material/material_asset.hpp"
#include "asset/reload_tracker.hpp"
#include "core/result.hpp"
#include "math/vector.hpp"
#include "render/material/static_mesh_material_resolver.hpp"
#include "render/resource/material.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <ios>
#include <optional>
#include <string_view>
#include <system_error>

namespace delta::grfx {
    namespace {

        [[nodiscard]] std::filesystem::path testRoot() {
            return std::filesystem::temp_directory_path() / "delta_grfx_reload_tracker_tests";
        }

        void writeTextFile(std::filesystem::path const &path, std::string_view text) {
            std::filesystem::create_directories(path.parent_path());
            std::ofstream output{path, std::ios::out | std::ios::binary | std::ios::trunc};
            output << text;
        }

        void forceTimestampChange(std::filesystem::path const &path) {
            std::error_code error_code;
            auto const      current_time = std::filesystem::last_write_time(path, error_code);
            if (error_code) {
                return;
            }

            std::filesystem::last_write_time(path, current_time + std::chrono::seconds{2}, error_code);
        }

        [[nodiscard]] asset::AssetServer mountedServer(std::filesystem::path const &root) {
            asset::AssetServer server;
            CHECK(core::ok(server.mountScheme("content", root)));
            return server;
        }

        [[nodiscard]] std::string_view materialText(std::string_view name) {
            if (name == "red") {
                return R"({
                    "name": "Red",
                    "base_color": [1.0, 0.0, 0.0, 1.0],
                    "alpha_mode": "opaque"
                })";
            }
            if (name == "green") {
                return R"({
                    "name": "Green",
                    "base_color": [0.0, 1.0, 0.0, 1.0],
                    "alpha_mode": "opaque"
                })";
            }
            if (name == "blue") {
                return R"({
                    "name": "Blue",
                    "base_color": [0.0, 0.0, 1.0, 1.0],
                    "alpha_mode": "opaque"
                })";
            }
            return "{}";
        }

        TEST_CASE("AssetReloadTracker reports untracked and unresolved assets") {
            std::filesystem::path const root = testRoot() / "unresolved";
            std::error_code             error_code;
            std::filesystem::remove_all(root, error_code);
            std::filesystem::create_directories(root, error_code);

            asset::AssetServer const server = mountedServer(root);

            asset::AssetReloadTracker tracker;
            CHECK(tracker.poll() == asset::AssetReloadState::Untracked);

            core::Status const builtin_status = tracker.track(server, std::string{asset::builtin::kPrimitiveShaderUri});
            CHECK(core::ok(builtin_status));
            CHECK(tracker.poll() == asset::AssetReloadState::Unresolved);
            CHECK(tracker.canonicalUri() == asset::builtin::kPrimitiveShaderUri);
            CHECK(tracker.resolvedPath().empty());

            asset::AssetReloadTracker invalid_tracker;
            core::Status const        invalid_status = invalid_tracker.track(server, "unknown://file.txt");
            CHECK_FALSE(core::ok(invalid_status));
            CHECK(invalid_tracker.poll() == asset::AssetReloadState::Untracked);

            std::filesystem::remove_all(root, error_code);
        }

        TEST_CASE("AssetReloadTracker polls file changes and accepts timestamps") {
            std::filesystem::path const root = testRoot() / "poll";
            std::filesystem::path const path = root / "tracked.txt";
            std::error_code             error_code;
            std::filesystem::remove_all(root, error_code);
            writeTextFile(path, "old");

            asset::AssetServer const server = mountedServer(root);

            asset::AssetReloadTracker tracker;
            core::Status const        track_status = tracker.track(server, "content://tracked.txt");
            CHECK(core::ok(track_status));
            if (!core::ok(track_status)) {
                std::filesystem::remove_all(root, error_code);
                return;
            }

            CHECK(tracker.poll() == asset::AssetReloadState::Unchanged);
            CHECK(tracker.canonicalUri() == "content://tracked.txt");
            CHECK(tracker.resolvedPath() == path.lexically_normal());

            writeTextFile(path, "new");
            forceTimestampChange(path);
            CHECK(tracker.poll() == asset::AssetReloadState::Changed);

            tracker.acceptCurrentTimestamp();
            CHECK(tracker.poll() == asset::AssetReloadState::Unchanged);

            std::filesystem::remove(path, error_code);
            CHECK(tracker.poll() == asset::AssetReloadState::Missing);

            std::filesystem::remove_all(root, error_code);
        }

        TEST_CASE("StaticMeshMaterialResolver reloads changed material files") {
            std::filesystem::path const root          = testRoot() / "material_reload";
            std::filesystem::path const material_path = root / "materials" / "test.material";
            std::error_code             error_code;
            std::filesystem::remove_all(root, error_code);
            writeTextFile(material_path, materialText("red"));

            asset::AssetServer const           server = mountedServer(root);
            render::StaticMeshMaterialResolver resolver;
            resolver.initialize(server);

            asset::material::MaterialAssetRef const material =
                asset::material::assetMaterialAssetRef("content://materials/test.material");
            render::MaterialDesc const first = resolver.resolve(material);
            CHECK(first.base_color == math::Vec4{1.0F, 0.0F, 0.0F, 1.0F});

            writeTextFile(material_path, materialText("green"));
            forceTimestampChange(material_path);

            render::MaterialDesc const second = resolver.resolve(material);
            CHECK(second.base_color == math::Vec4{0.0F, 1.0F, 0.0F, 1.0F});

            resolver.shutdown();
            std::filesystem::remove_all(root, error_code);
        }

        TEST_CASE("StaticMeshMaterialResolver preserves cached material after reload failure and override wins") {
            std::filesystem::path const root          = testRoot() / "material_failure";
            std::filesystem::path const material_path = root / "materials" / "test.material";
            std::error_code             error_code;
            std::filesystem::remove_all(root, error_code);
            writeTextFile(material_path, materialText("red"));

            asset::AssetServer const           server = mountedServer(root);
            render::StaticMeshMaterialResolver resolver;
            resolver.initialize(server);

            asset::material::MaterialAssetRef const material =
                asset::material::assetMaterialAssetRef("content://materials/test.material");
            render::MaterialDesc const first = resolver.resolve(material);
            CHECK(first.base_color == math::Vec4{1.0F, 0.0F, 0.0F, 1.0F});

            writeTextFile(material_path, "{");
            forceTimestampChange(material_path);

            render::MaterialDesc const failed_reload = resolver.resolve(material);
            CHECK(failed_reload.base_color == math::Vec4{1.0F, 0.0F, 0.0F, 1.0F});

            render::MaterialDesc const override_material{
                .pipeline           = {},
                .base_color         = math::Vec4{0.0F, 0.0F, 1.0F, 1.0F},
                .base_color_texture = std::nullopt,
                .alpha_mode         = asset::material::MaterialAlphaMode::Opaque,
            };
            resolver.setOverride("content://materials/test.material", override_material);
            writeTextFile(material_path, materialText("green"));
            forceTimestampChange(material_path);

            render::MaterialDesc const override_result = resolver.resolve(material);
            CHECK(override_result.base_color == math::Vec4{0.0F, 0.0F, 1.0F, 1.0F});

            resolver.shutdown();
            std::filesystem::remove_all(root, error_code);
        }

    } // namespace
} // namespace delta::grfx
