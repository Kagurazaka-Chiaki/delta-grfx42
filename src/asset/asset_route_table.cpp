#include "asset/asset_route_table.hpp"

#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace delta::grfx::asset {
    namespace {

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

    } // namespace

    void AssetRouteTable::clear() noexcept {
        route_roots_.clear();
    }

    AssetMountStatus AssetRouteTable::mountScheme(std::string scheme, std::filesystem::path root) {
        AssetSchemeParseResult scheme_result = AssetScheme::parse(scheme);
        if (!core::ok(scheme_result)) {
            return core::fail(
                core::ErrorCode::InvalidArgument,
                "Asset scheme must be non-empty and contain only lowercase letters, digits, '_' or '-'."
            );
        }

        if (root.empty()) {
            return core::fail(core::ErrorCode::InvalidArgument, "Asset route root cannot be empty.");
        }

        route_roots_.insert_or_assign(std::move(scheme_result->value), normalizedAbsolutePath(root));
        return {};
    }

    AssetRouteResult AssetRouteTable::routeRoot(std::string_view scheme) const {
        AssetSchemeParseResult scheme_result = AssetScheme::parse(scheme);
        if (!core::ok(scheme_result)) {
            return core::fail(
                core::ErrorCode::InvalidArgument,
                "Asset route scheme must be non-empty and contain only lowercase letters, digits, '_' or '-'."
            );
        }

        auto const route_it = route_roots_.find(scheme_result->value);
        if (route_it == route_roots_.end()) {
            return core::fail(core::ErrorCode::InvalidArgument, "Asset route scheme is not mounted.");
        }

        return AssetRoute{
            .scheme = route_it->first,
            .root   = route_it->second,
        };
    }

    AssetResolveResult AssetRouteTable::resolve(AssetUri uri) const {
        auto const route_it = route_roots_.find(uri.scheme);
        if (route_it == route_roots_.end()) {
            return core::fail(core::ErrorCode::InvalidArgument, "Asset URI scheme is not mounted.");
        }

        std::filesystem::path const resolved_path =
            normalizedAbsolutePath(route_it->second / std::filesystem::path{uri.path});
        if (!isPathInsideRoot(resolved_path, route_it->second)) {
            return core::fail(core::ErrorCode::InvalidArgument, "Asset URI resolves outside of its mounted route root.");
        }

        return AssetResolvedPath{
            .uri           = std::move(uri),
            .resolved_path = resolved_path,
        };
    }

} // namespace delta::grfx::asset
