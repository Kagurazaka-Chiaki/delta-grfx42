#include "asset/asset_server.hpp"
#include "asset/texture/texture_asset.hpp"
#include "asset/texture/texture_loader.hpp"
#include "core/result.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <string_view>

#include "coordinate/texture.hpp"

namespace delta::grfx::asset::texture {
    namespace {

        [[nodiscard]] std::filesystem::path testRoot() {
            return std::filesystem::temp_directory_path() / "delta_grfx_texture_loader_tests";
        }

        [[nodiscard]] AssetServer mountedContentServer() {
            AssetServer        server;
            core::Status const mount = server.mountScheme("content", std::filesystem::path{DELTA_GRFX_CONTENT_DIR});
            CHECK(core::ok(mount));
            return server;
        }

        [[nodiscard]] std::filesystem::path writeBinaryFile(
            std::filesystem::path const &path,
            std::string_view             text
        ) {
            std::filesystem::create_directories(path.parent_path());
            std::ofstream output{path, std::ios::out | std::ios::binary | std::ios::trunc};
            output.write(text.data(), static_cast<std::streamsize>(text.size()));
            return path;
        }

        TEST_CASE("texture asset loader reads RGBA8 sRGB content texture") {
            AssetServer const            server = mountedContentServer();
            TextureAssetLoader const     loader{server};
            TextureAssetLoadResult const result = loader.load("content://textures/checkerboard.png");

            CHECK(core::ok(result));
            if (!core::ok(result)) {
                return;
            }

            CHECK(result->uri.canonical_uri == "content://textures/checkerboard.png");
            CHECK(result->resolved_path.filename() == "checkerboard.png");
            CHECK(result->width > 0);
            CHECK(result->height > 0);
            CHECK(result->format == image::PixelFormat::R8G8B8A8Srgb);
            CHECK(result->pixels.size() == static_cast<core::usize>(result->width) * static_cast<core::usize>(result->height) * 4U);
            CHECK(result->isValid());
        }

        TEST_CASE("texture asset loader flips decoded pixels vertically") {
            std::filesystem::path const root = testRoot();
            std::error_code             error_code;
            std::filesystem::remove_all(root, error_code);

            std::filesystem::path const texture_path = writeBinaryFile(
                root / "textures" / "quad.ppm",
                std::string_view{
                    "P6\n2 2\n255\n"
                    "\xff\x00\x00\x00\xff\x00"
                    "\x00\x00\xff\xff\xff\xff",
                    23U
                }
            );

            AssetServer server;
            CHECK(core::ok(server.mountScheme("content", root)));
            TextureAssetLoader const loader{server};

            TextureAssetLoadResult const normal = loader.load("content://textures/quad.ppm");
            CHECK(core::ok(normal));
            if (!core::ok(normal)) {
                std::filesystem::remove_all(root, error_code);
                return;
            }

            TextureAssetLoadResult const flipped = loader.load(
                assetTextureAssetRef("content://textures/quad.ppm", coordinate::TextureVOrigin::Bottom)
            );
            CHECK(core::ok(flipped));
            if (!core::ok(flipped)) {
                std::filesystem::remove_all(root, error_code);
                return;
            }

            CHECK(normal->resolved_path == texture_path.lexically_normal());
            CHECK(normal->width == 2);
            CHECK(normal->height == 2);
            CHECK(flipped->width == normal->width);
            CHECK(flipped->height == normal->height);

            constexpr core::usize kRowSize = 2U * 4U;
            bool const            normal_first_row_matches_flipped_last =
                std::equal(normal->pixels.begin(), normal->pixels.begin() + kRowSize, flipped->pixels.begin() + kRowSize);
            bool const normal_last_row_matches_flipped_first =
                std::equal(normal->pixels.begin() + kRowSize, normal->pixels.end(), flipped->pixels.begin());
            bool const rows_are_distinct =
                !std::equal(normal->pixels.begin(), normal->pixels.begin() + kRowSize, normal->pixels.begin() + kRowSize);

            CHECK(rows_are_distinct);
            CHECK(normal_first_row_matches_flipped_last);
            CHECK(normal_last_row_matches_flipped_first);

            std::filesystem::remove_all(root, error_code);
        }

        TEST_CASE("texture asset loader reads embedded GLB image virtual URI") {
            AssetServer const            server = mountedContentServer();
            TextureAssetLoader const     loader{server};
            TextureAssetLoadResult const result = loader.load("content://models/Avocado.glb#image=0");

            CHECK(core::ok(result));
            if (!core::ok(result)) {
                return;
            }

            CHECK(result->uri.canonical_uri == "content://models/Avocado.glb#image=0");
            CHECK(result->resolved_path.filename() == "Avocado.glb");
            CHECK(result->width > 0);
            CHECK(result->height > 0);
            CHECK(result->format == image::PixelFormat::R8G8B8A8Srgb);
            CHECK(result->isValid());
        }

        TEST_CASE("texture asset loader reads all DamagedHelmet embedded material images") {
            AssetServer const        server = mountedContentServer();
            TextureAssetLoader const loader{server};

            for (int image_index = 0; image_index < 5; ++image_index) {
                std::string const            uri    = "content://models/DamagedHelmet.glb#image=" + std::to_string(image_index);
                TextureAssetLoadResult const result = loader.load(uri);
                CHECK(core::ok(result));
                if (!core::ok(result)) {
                    continue;
                }

                CHECK(result->uri.canonical_uri == uri);
                CHECK(result->resolved_path.filename() == "DamagedHelmet.glb");
                CHECK(result->width > 0);
                CHECK(result->height > 0);
                CHECK(result->format == image::PixelFormat::R8G8B8A8Srgb);
                CHECK_FALSE(result->pixels.empty());
                CHECK(result->isValid());
            }
        }

        TEST_CASE("texture asset loader reports invalid texture inputs") {
            AssetServer const        server = mountedContentServer();
            TextureAssetLoader const loader{server};

            TextureAssetLoadResult const missing = loader.load("content://textures/missing.png");
            CHECK_FALSE(core::ok(missing));
            if (!core::ok(missing)) {
                CHECK(!missing.error().message.empty());
            }

            TextureAssetLoadResult const directory = loader.load("content://textures");
            CHECK_FALSE(core::ok(directory));
            if (!core::ok(directory)) {
                CHECK(!directory.error().message.empty());
            }

            TextureAssetLoadResult const unsupported = loader.load("content://models/simple.obj");
            CHECK_FALSE(core::ok(unsupported));
            if (!core::ok(unsupported)) {
                CHECK(!unsupported.error().message.empty());
            }

            TextureAssetLoadResult const invalid_image = loader.load("content://models/Avocado.glb#image=999");
            CHECK_FALSE(core::ok(invalid_image));
            if (!core::ok(invalid_image)) {
                CHECK(invalid_image.error().code == core::ErrorCode::InvalidArgument);
                CHECK(!invalid_image.error().message.empty());
            }

            TextureAssetLoadResult const non_glb_fragment = loader.load("content://textures/checkerboard.png#image=0");
            CHECK_FALSE(core::ok(non_glb_fragment));
            if (!core::ok(non_glb_fragment)) {
                CHECK(non_glb_fragment.error().code == core::ErrorCode::UnsupportedFormat);
                CHECK(!non_glb_fragment.error().message.empty());
            }
        }

    } // namespace
} // namespace delta::grfx::asset::texture
