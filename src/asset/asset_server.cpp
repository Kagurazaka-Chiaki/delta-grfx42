#include "asset/asset_server.hpp"

#include "core/hash.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <ios>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace delta::grfx::asset {
    namespace {

        [[nodiscard]] std::string joinedAssetPath(std::string_view parent, std::string_view name) {
            if (parent.empty()) {
                return std::string{name};
            }

            std::string result;
            result.reserve(parent.size() + 1 + name.size());
            result.append(parent);
            result.push_back('/');
            result.append(name);
            return result;
        }

        [[nodiscard]] std::filesystem::path normalizedAbsolutePath(std::filesystem::path const &path) {
            std::error_code             error_code;
            std::filesystem::path const absolute_path = std::filesystem::absolute(path, error_code);
            if (error_code) {
                return path.lexically_normal();
            }

            return absolute_path.lexically_normal();
        }

        [[nodiscard]] bool isPathInsideRoot(
            std::filesystem::path const &path,
            std::filesystem::path const &root
        ) {
            std::filesystem::path const normalized_path = path.lexically_normal();
            std::filesystem::path const normalized_root = root.lexically_normal();

            auto path_it = normalized_path.begin();
            auto root_it = normalized_root.begin();
            for (; root_it != normalized_root.end(); ++root_it, ++path_it) {
                if (path_it == normalized_path.end() || *path_it != *root_it) {
                    return false;
                }
            }

            return true;
        }

        [[nodiscard]] core::u64 fileSizeOrZero(std::filesystem::directory_entry const &entry) {
            std::error_code error_code;
            if (entry.is_directory(error_code) || error_code) {
                return 0;
            }

            std::uintmax_t const size = entry.file_size(error_code);
            if (error_code) {
                return 0;
            }

            return static_cast<core::u64>(size);
        }

    } // namespace

    void AssetServer::clear() noexcept {
        routes_.clear();
    }

    AssetMountStatus AssetServer::mountScheme(std::string scheme, std::filesystem::path root) {
        return routes_.mountScheme(std::move(scheme), std::move(root));
    }

    AssetParseResult AssetServer::parseUri(std::string_view uri) const {
        return AssetUri::parse(uri);
    }

    AssetResolveResult AssetServer::resolveUri(std::string_view uri) const {
        AssetParseResult parse_result = parseUri(uri);
        if (!core::ok(parse_result)) {
            return core::fail(std::move(parse_result.error()));
        }

        return routes_.resolve(std::move(*parse_result));
    }

    AssetRouteResult AssetServer::routeRoot(std::string_view scheme) const {
        return routes_.routeRoot(scheme);
    }

    AssetDirectoryListResult AssetServer::listDirectory(
        std::string_view scheme,
        std::string_view relative_path
    ) const {
        AssetPathParseResult path_result = AssetPath::parseDirectory(relative_path);
        if (!core::ok(path_result)) {
            return core::fail(std::move(path_result.error()));
        }
        std::string const normalized_relative_path = std::move(path_result->value);

        AssetRouteResult route_result = routeRoot(scheme);
        if (!core::ok(route_result)) {
            return core::fail(std::move(route_result.error()));
        }

        std::filesystem::path const directory_path =
            normalizedAbsolutePath(route_result->root / std::filesystem::path{normalized_relative_path});
        if (!isPathInsideRoot(directory_path, route_result->root)) {
            return core::fail(
                core::ErrorCode::InvalidArgument,
                "Asset directory path resolves outside of its mounted route root."
            );
        }

        std::error_code error_code;
        if (!std::filesystem::exists(directory_path, error_code)) {
            return core::fail(core::ErrorCode::FileNotFound, "Asset directory does not exist.");
        }

        if (!std::filesystem::is_directory(directory_path, error_code)) {
            return core::fail(
                core::ErrorCode::InvalidArgument,
                "Asset directory path does not resolve to a directory."
            );
        }

        std::filesystem::directory_iterator directory_it{directory_path, error_code};
        if (error_code) {
            return core::fail(core::ErrorCode::IoError, "Failed to open asset directory for reading.");
        }

        std::vector<AssetDirectoryEntry>          entries;
        std::filesystem::directory_iterator const directory_end{};
        while (directory_it != directory_end) {
            std::filesystem::directory_entry const &entry        = *directory_it;
            std::string const                       name         = entry.path().filename().string();
            std::string const                       entry_path   = joinedAssetPath(normalized_relative_path, name);
            std::string const                       entry_uri    = canonicalAssetUri(route_result->scheme, entry_path);
            bool const                              is_directory = entry.is_directory(error_code);
            core::u64 const                         size_bytes   = fileSizeOrZero(entry);
            bool const                              directory    = !error_code && is_directory;

            entries.push_back(
                {
                    .name          = name,
                    .relative_path = entry_path,
                    .uri           = entry_uri,
                    .id            = AssetId{core::hashString64(entry_uri)},
                    .directory     = directory,
                    .size_bytes    = size_bytes,
                }
            );
            error_code.clear();
            directory_it.increment(error_code);
            if (error_code) {
                return core::fail(core::ErrorCode::IoError, "Failed while reading asset directory.");
            }
        }

        std::ranges::sort(entries, [](AssetDirectoryEntry const &lhs, AssetDirectoryEntry const &rhs) {
            if (lhs.directory != rhs.directory) {
                return lhs.directory && !rhs.directory;
            }

            return lhs.name < rhs.name;
        });

        return AssetDirectoryList{
            .scheme        = route_result->scheme,
            .relative_path = normalized_relative_path,
            .root          = route_result->root,
            .entries       = std::move(entries),
        };
    }

    AssetParseResult AssetServer::assetIdFor(std::string_view uri) const {
        return parseUri(uri);
    }

    AssetTextLoadResult AssetServer::loadTextAsset(std::string_view uri) const {
        AssetParseResult parse_result = parseUri(uri);
        if (!core::ok(parse_result)) {
            return core::fail(std::move(parse_result.error()));
        }

        if (builtin_provider_.owns(*parse_result)) {
            builtin::BuiltinTextAssetLoadResult text_asset =
                builtin_provider_.loadTextAsset(std::move(*parse_result));
            if (!core::ok(text_asset)) {
                return core::fail(std::move(text_asset.error()));
            }

            return AssetTextAsset{
                .uri           = std::move(text_asset->uri),
                .resolved_path = {},
                .text          = std::move(text_asset->text),
            };
        }

        AssetResolveResult resolve_result = routes_.resolve(std::move(*parse_result));
        if (!core::ok(resolve_result)) {
            return core::fail(std::move(resolve_result.error()));
        }

        std::error_code error_code;
        if (!std::filesystem::exists(resolve_result->resolved_path, error_code)) {
            return core::fail(core::ErrorCode::FileNotFound, "Asset file does not exist.");
        }

        std::ifstream input{resolve_result->resolved_path, std::ios::in | std::ios::binary};
        if (!input) {
            return core::fail(core::ErrorCode::IoError, "Failed to open asset file for reading.");
        }

        std::ostringstream output;
        output << input.rdbuf();
        if (!input.good() && !input.eof()) {
            return core::fail(core::ErrorCode::IoError, "Failed while reading asset file.");
        }

        return AssetTextAsset{
            .uri           = std::move(resolve_result->uri),
            .resolved_path = std::move(resolve_result->resolved_path),
            .text          = output.str(),
        };
    }

    builtin::BuiltinAssetProvider const &AssetServer::builtinAssets() const noexcept {
        return builtin_provider_;
    }

} // namespace delta::grfx::asset
