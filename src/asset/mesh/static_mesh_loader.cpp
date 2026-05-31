#include "asset/mesh/static_mesh_loader.hpp"

#include "asset/asset_server.hpp"
#include "asset/mesh/import_result.hpp"
#include "asset/mesh/obj_importer.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace delta::grfx::asset::mesh {
    namespace {

        [[nodiscard]] std::string lowercaseExtension(std::filesystem::path const &path) {
            std::string extension = path.extension().string();
            std::ranges::transform(extension, extension.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return extension;
        }

    } // namespace

    StaticMeshAssetLoader::StaticMeshAssetLoader(asset::AssetServer const &asset_server) noexcept
        : asset_server_{asset_server} {
    }

    StaticMeshAssetLoadResult StaticMeshAssetLoader::load(std::string_view uri) const {
        return load(uri, StaticMeshAssetLoadOptions{});
    }

    StaticMeshAssetLoadResult StaticMeshAssetLoader::load(StaticMeshAssetRef const &static_mesh) const {
        std::string      builtin_uri;
        std::string_view uri = static_mesh.canonical_uri;
        if (static_mesh.kind == StaticMeshAssetRefKind::Builtin && uri.empty()) {
            switch (static_mesh.builtin) {
                case BuiltinStaticMeshAssetKind::Cube:
                    builtin_uri = builtinCubeStaticMeshAssetRef().canonical_uri;
                    break;
            }
            uri = builtin_uri;
        }

        return load(
            uri,
            StaticMeshAssetLoadOptions{
                .obj_transform = staticMeshImportTransform(static_mesh.source_space, static_mesh.target_space),
            }
        );
    }

    StaticMeshAssetLoadResult StaticMeshAssetLoader::load(
        std::string_view           uri,
        StaticMeshAssetLoadOptions options
    ) const {
        AssetParseResult parse_result = asset_server_.parseUri(uri);
        if (!core::ok(parse_result)) {
            return core::fail(std::move(parse_result.error()));
        }

        if (asset_server_.builtinAssets().owns(*parse_result)) {
            auto static_mesh = asset_server_.builtinAssets().loadStaticMeshAsset(*parse_result);
            if (!core::ok(static_mesh)) {
                return core::fail(std::move(static_mesh.error()));
            }

            return StaticMeshAssetLoad{
                .uri           = std::move(*parse_result),
                .resolved_path = {},
                .asset         = std::move(*static_mesh),
            };
        }

        AssetResolveResult resolve_result = asset_server_.resolveUri(uri);
        if (!core::ok(resolve_result)) {
            return core::fail(std::move(resolve_result.error()));
        }

        std::string const extension = lowercaseExtension(resolve_result->resolved_path);
        if (extension != ".obj") {
            return core::fail(
                core::ErrorCode::UnsupportedFormat,
                "Static mesh asset format is not supported. Only OBJ and builtin static meshes are supported."
            );
        }

        std::error_code error_code;
        if (!std::filesystem::exists(resolve_result->resolved_path, error_code)) {
            return core::fail(core::ErrorCode::FileNotFound, "Static mesh asset file does not exist.");
        }

        if (!std::filesystem::is_regular_file(resolve_result->resolved_path, error_code) || error_code) {
            return core::fail(
                core::ErrorCode::InvalidArgument,
                "Static mesh asset URI does not resolve to a regular file."
            );
        }

        StaticMeshImportResult import_result = importObjStaticMesh(
            resolve_result->resolved_path,
            ObjStaticMeshImportOptions{
                .transform            = options.obj_transform,
                .source_canonical_uri = resolve_result->uri.canonical_uri,
            }
        );
        if (!core::ok(import_result)) {
            return core::fail(std::move(import_result.error()));
        }

        return StaticMeshAssetLoad{
            .uri           = std::move(resolve_result->uri),
            .resolved_path = std::move(resolve_result->resolved_path),
            .asset         = std::move(*import_result),
        };
    }

} // namespace delta::grfx::asset::mesh
