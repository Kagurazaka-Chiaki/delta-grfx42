#include "asset/asset_server.hpp"
#include "asset/builtin/catalog.hpp"
#include "asset/material/material_asset.hpp"
#include "asset/material/material_loader.hpp"
#include "asset/texture/texture_asset.hpp"
#include "core/hash.hpp"
#include "core/result.hpp"
#include "math/vector.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <string_view>

#include "coordinate/texture.hpp"

namespace delta::grfx::asset::material {
    namespace {

        [[nodiscard]] std::filesystem::path testRoot() {
            return std::filesystem::temp_directory_path() / "delta_grfx_material_asset_tests";
        }

        [[nodiscard]] std::filesystem::path writeMaterialFile(std::string_view text) {
            std::filesystem::path const root = testRoot();
            std::error_code             error_code;
            std::filesystem::remove_all(root, error_code);
            std::filesystem::create_directories(root / "materials", error_code);

            std::filesystem::path const path = root / "materials" / "test.material";
            std::ofstream               output{path, std::ios::out | std::ios::binary};
            output << text;
            return path;
        }

        TEST_CASE("builtin default material asset ref stores stable builtin uri and id") {
            MaterialAssetRef const material = builtinDefaultMaterialAssetRef();

            CHECK(material.asset_id.isValid());
            CHECK(material.canonical_uri == std::string{asset::builtin::kDefaultMaterialUri});
            CHECK(material.asset_id.value == core::hashString64(asset::builtin::kDefaultMaterialUri));
        }

        TEST_CASE("builtin default material asset defines base color mvp") {
            MaterialAsset const material = makeBuiltinMaterialAsset(BuiltinMaterialAssetKind::Default);

            CHECK(material.name == "Default");
            CHECK(material.base_color == math::Vec4{0.8F, 0.8F, 0.8F, 1.0F});
            CHECK(material.metallic_factor == 1.0F);
            CHECK(material.roughness_factor == 1.0F);
            CHECK(material.normal_scale == 1.0F);
            CHECK(material.occlusion_strength == 1.0F);
            CHECK(material.emissive_factor == math::Vec3{});
            CHECK(material.alpha_mode == MaterialAlphaMode::Opaque);
            CHECK(material.alpha_cutoff == 0.5F);
            CHECK_FALSE(material.double_sided);
        }

        TEST_CASE("asset material ref stores canonical uri and stable id") {
            MaterialAssetRef const material = assetMaterialAssetRef("content://materials/default.material");

            CHECK(material.asset_id.isValid());
            CHECK(material.canonical_uri == "content://materials/default.material");
            CHECK(material.asset_id.value == core::hashString64("content://materials/default.material"));
        }

        TEST_CASE("texture asset ref stores canonical uri and stable id") {
            asset::texture::TextureAssetRef const texture = asset::texture::assetTextureAssetRef(
                "content://textures/checkerboard.png",
                coordinate::TextureVOrigin::Top
            );
            asset::texture::TextureAssetRef const bottom_origin_texture = asset::texture::assetTextureAssetRef(
                "content://textures/checkerboard.png",
                coordinate::TextureVOrigin::Bottom
            );

            CHECK(texture.asset_id.isValid());
            CHECK(texture.canonical_uri == "content://textures/checkerboard.png");
            CHECK(texture.asset_id.value == core::hashString64("content://textures/checkerboard.png#v_origin=top"));
            CHECK(texture.v_origin == coordinate::TextureVOrigin::Top);
            CHECK(bottom_origin_texture.asset_id.isValid());
            CHECK(bottom_origin_texture.canonical_uri == "content://textures/checkerboard.png");
            CHECK(
                bottom_origin_texture.asset_id.value ==
                core::hashString64("content://textures/checkerboard.png#v_origin=bottom")
            );
            CHECK(bottom_origin_texture.v_origin == coordinate::TextureVOrigin::Bottom);
            CHECK_FALSE(texture == bottom_origin_texture);
        }

        TEST_CASE("material asset parser reads object texture origin") {
            MaterialAssetParseResult const result = parseMaterialAssetJson(
                R"({
                    "name": "Red",
                    "base_color": [1.0, 0.1, 0.05, 1.0],
                    "metallic_factor": 0.25,
                    "roughness_factor": 0.75,
                    "base_color_texture": {
                        "uri": "content://textures/checkerboard.png",
                        "v_origin": "top"
                    },
                    "metallic_roughness_texture": {
                        "uri": "content://textures/checkerboard_mr.png",
                        "v_origin": "top"
                    },
                    "normal_texture": {
                        "uri": "content://textures/checkerboard_normal.png",
                        "v_origin": "top"
                    },
                    "occlusion_texture": {
                        "uri": "content://textures/checkerboard_occlusion.png",
                        "v_origin": "top"
                    },
                    "emissive_texture": {
                        "uri": "content://textures/checkerboard_emissive.png",
                        "v_origin": "top"
                    },
                    "normal_scale": 0.5,
                    "occlusion_strength": 0.8,
                    "emissive_factor": [0.2, 0.3, 0.4],
                    "alpha_cutoff": 0.45,
                    "double_sided": true,
                    "alpha_mode": "blend"
                })"
            );

            CHECK(core::ok(result));
            if (!core::ok(result)) {
                return;
            }
            CHECK(result->name == "Red");
            CHECK(result->base_color == math::Vec4{1.0F, 0.1F, 0.05F, 1.0F});
            CHECK(result->base_color_texture.has_value());
            if (result->base_color_texture.has_value()) {
                CHECK(result->base_color_texture->canonical_uri == "content://textures/checkerboard.png");
                CHECK(result->base_color_texture->v_origin == coordinate::TextureVOrigin::Top);
            }
            CHECK(result->metallic_roughness_texture.has_value());
            if (result->metallic_roughness_texture.has_value()) {
                CHECK(result->metallic_roughness_texture->canonical_uri == "content://textures/checkerboard_mr.png");
                CHECK(result->metallic_roughness_texture->v_origin == coordinate::TextureVOrigin::Top);
            }
            CHECK(result->normal_texture.has_value());
            if (result->normal_texture.has_value()) {
                CHECK(result->normal_texture->canonical_uri == "content://textures/checkerboard_normal.png");
                CHECK(result->normal_texture->v_origin == coordinate::TextureVOrigin::Top);
            }
            CHECK(result->occlusion_texture.has_value());
            if (result->occlusion_texture.has_value()) {
                CHECK(result->occlusion_texture->canonical_uri == "content://textures/checkerboard_occlusion.png");
                CHECK(result->occlusion_texture->v_origin == coordinate::TextureVOrigin::Top);
            }
            CHECK(result->emissive_texture.has_value());
            if (result->emissive_texture.has_value()) {
                CHECK(result->emissive_texture->canonical_uri == "content://textures/checkerboard_emissive.png");
                CHECK(result->emissive_texture->v_origin == coordinate::TextureVOrigin::Top);
            }
            CHECK(result->metallic_factor == 0.25F);
            CHECK(result->roughness_factor == 0.75F);
            CHECK(result->normal_scale == 0.5F);
            CHECK(result->occlusion_strength == 0.8F);
            CHECK(result->emissive_factor == math::Vec3{0.2F, 0.3F, 0.4F});
            CHECK(result->alpha_mode == MaterialAlphaMode::Blend);
            CHECK(result->alpha_cutoff == 0.45F);
            CHECK(result->double_sided);
        }

        TEST_CASE("material asset parser reads bottom-origin texture") {
            MaterialAssetParseResult const result = parseMaterialAssetJson(
                R"({
                    "name": "VikingRoom",
                    "base_color": [1.0, 1.0, 1.0, 1.0],
                    "base_color_texture": {
                        "uri": "content://textures/viking_room.png",
                        "v_origin": "bottom"
                    },
                    "alpha_mode": "opaque"
                })"
            );

            CHECK(core::ok(result));
            if (!core::ok(result)) {
                return;
            }
            CHECK(result->base_color_texture.has_value());
            if (result->base_color_texture.has_value()) {
                CHECK(result->base_color_texture->canonical_uri == "content://textures/viking_room.png");
                CHECK(result->base_color_texture->v_origin == coordinate::TextureVOrigin::Bottom);
            }
        }

        TEST_CASE("material asset parser reports invalid JSON fields") {
            MaterialAssetParseResult const invalid_json = parseMaterialAssetJson("{");
            CHECK_FALSE(core::ok(invalid_json));
            if (!core::ok(invalid_json)) {
                CHECK(invalid_json.error().code == core::ErrorCode::ParseError);
            }

            MaterialAssetParseResult const invalid_color = parseMaterialAssetJson(
                R"({
                    "base_color": [1.0, "bad", 1.0, 1.0]
                })"
            );
            CHECK_FALSE(core::ok(invalid_color));
            if (!core::ok(invalid_color)) {
                CHECK(invalid_color.error().code == core::ErrorCode::ParseError);
            }

            MaterialAssetParseResult const invalid_alpha = parseMaterialAssetJson(
                R"({
                    "alpha_mode": "transparent"
                })"
            );
            CHECK_FALSE(core::ok(invalid_alpha));
            if (!core::ok(invalid_alpha)) {
                CHECK(invalid_alpha.error().code == core::ErrorCode::ParseError);
            }

            MaterialAssetParseResult const invalid_metallic = parseMaterialAssetJson(
                R"({
                    "metallic_factor": "metal"
                })"
            );
            CHECK_FALSE(core::ok(invalid_metallic));
            if (!core::ok(invalid_metallic)) {
                CHECK(invalid_metallic.error().code == core::ErrorCode::ParseError);
            }

            MaterialAssetParseResult const invalid_roughness = parseMaterialAssetJson(
                R"({
                    "roughness_factor": "rough"
                })"
            );
            CHECK_FALSE(core::ok(invalid_roughness));
            if (!core::ok(invalid_roughness)) {
                CHECK(invalid_roughness.error().code == core::ErrorCode::ParseError);
            }

            MaterialAssetParseResult const invalid_texture = parseMaterialAssetJson(
                R"({
                    "base_color_texture": 42
                })"
            );
            CHECK_FALSE(core::ok(invalid_texture));
            if (!core::ok(invalid_texture)) {
                CHECK(invalid_texture.error().code == core::ErrorCode::ParseError);
            }

            MaterialAssetParseResult const string_texture = parseMaterialAssetJson(
                R"({
                    "base_color_texture": "content://textures/checkerboard.png"
                })"
            );
            CHECK_FALSE(core::ok(string_texture));
            if (!core::ok(string_texture)) {
                CHECK(string_texture.error().code == core::ErrorCode::ParseError);
            }

            MaterialAssetParseResult const missing_texture_uri = parseMaterialAssetJson(
                R"({
                    "base_color_texture": {
                        "v_origin": "top"
                    }
                })"
            );
            CHECK_FALSE(core::ok(missing_texture_uri));
            if (!core::ok(missing_texture_uri)) {
                CHECK(missing_texture_uri.error().code == core::ErrorCode::ParseError);
            }

            MaterialAssetParseResult const invalid_texture_uri = parseMaterialAssetJson(
                R"({
                    "base_color_texture": {
                        "uri": 42,
                        "v_origin": "top"
                    }
                })"
            );
            CHECK_FALSE(core::ok(invalid_texture_uri));
            if (!core::ok(invalid_texture_uri)) {
                CHECK(invalid_texture_uri.error().code == core::ErrorCode::ParseError);
            }

            MaterialAssetParseResult const missing_texture_origin = parseMaterialAssetJson(
                R"({
                    "base_color_texture": {
                        "uri": "content://textures/checkerboard.png"
                    }
                })"
            );
            CHECK_FALSE(core::ok(missing_texture_origin));
            if (!core::ok(missing_texture_origin)) {
                CHECK(missing_texture_origin.error().code == core::ErrorCode::ParseError);
            }

            MaterialAssetParseResult const invalid_texture_origin = parseMaterialAssetJson(
                R"({
                    "base_color_texture": {
                        "uri": "content://textures/checkerboard.png",
                        "v_origin": "center"
                    }
                })"
            );
            CHECK_FALSE(core::ok(invalid_texture_origin));
            if (!core::ok(invalid_texture_origin)) {
                CHECK(invalid_texture_origin.error().code == core::ErrorCode::ParseError);
            }

            MaterialAssetParseResult const old_flip_y_texture = parseMaterialAssetJson(
                R"({
                    "base_color_texture": {
                        "uri": "content://textures/checkerboard.png",
                        "flip_y": true
                    }
                })"
            );
            CHECK_FALSE(core::ok(old_flip_y_texture));
            if (!core::ok(old_flip_y_texture)) {
                CHECK(old_flip_y_texture.error().code == core::ErrorCode::ParseError);
            }
        }

        TEST_CASE("material asset loader reads .material JSON through AssetServer") {
            std::filesystem::path const path = writeMaterialFile(
                R"({
                    "name": "Loaded",
                    "base_color": [0.25, 0.5, 0.75, 1.0],
                    "alpha_mode": "opaque"
                })"
            );

            AssetServer server;
            CHECK(core::ok(server.mountScheme("content", testRoot())));
            MaterialAssetLoader const     loader{server};
            MaterialAssetLoadResult const result = loader.load("content://materials/test.material");

            CHECK(core::ok(result));
            if (!core::ok(result)) {
                std::error_code error_code;
                std::filesystem::remove_all(testRoot(), error_code);
                return;
            }
            CHECK(result->uri.canonical_uri == "content://materials/test.material");
            CHECK(result->resolved_path == path.lexically_normal());
            CHECK(result->asset.name == "Loaded");
            CHECK(result->asset.base_color == math::Vec4{0.25F, 0.5F, 0.75F, 1.0F});
            CHECK(result->asset.alpha_mode == MaterialAlphaMode::Opaque);

            std::error_code error_code;
            std::filesystem::remove_all(testRoot(), error_code);
        }

        TEST_CASE("material asset loader reads default material from content") {
            AssetServer server;
            auto const  mount = server.mountScheme("content", std::filesystem::path{DELTA_GRFX_CONTENT_DIR});
            CHECK(core::ok(mount));
            if (!core::ok(mount)) {
                return;
            }

            MaterialAssetLoader const     loader{server};
            MaterialAssetLoadResult const result = loader.load("content://materials/default.material");

            CHECK(core::ok(result));
            if (!core::ok(result)) {
                return;
            }
            CHECK(result->uri.canonical_uri == "content://materials/default.material");
            CHECK(result->resolved_path.filename() == "default.material");
        }

        TEST_CASE("material asset loader loads builtin default through virtual provider") {
            AssetServer                   server;
            MaterialAssetLoader const     loader{server};
            MaterialAssetLoadResult const result = loader.load(asset::builtin::kDefaultMaterialUri);

            CHECK(core::ok(result));
            if (!core::ok(result)) {
                return;
            }
            CHECK(result->uri.canonical_uri == std::string{asset::builtin::kDefaultMaterialUri});
            CHECK(result->resolved_path.empty());
            CHECK(result->asset.name == "Default");
            CHECK(result->asset.base_color == math::Vec4{0.8F, 0.8F, 0.8F, 1.0F});
            CHECK(result->asset.alpha_mode == MaterialAlphaMode::Opaque);
        }

    } // namespace
} // namespace delta::grfx::asset::material
