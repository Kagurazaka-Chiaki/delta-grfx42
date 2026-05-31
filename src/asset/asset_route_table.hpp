#ifndef DELTA_GRFX_ASSET_ASSET_ROUTE_TABLE_HPP
#define DELTA_GRFX_ASSET_ASSET_ROUTE_TABLE_HPP

#include "asset/asset_uri.hpp"
#include "core/result.hpp"

#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>

namespace delta::grfx::asset {

    struct AssetResolvedPath {
        AssetUri              uri;
        std::filesystem::path resolved_path;
    };

    struct AssetRoute {
        std::string           scheme;
        std::filesystem::path root;
    };

    using AssetMountStatus   = core::Status;
    using AssetResolveResult = core::Result<AssetResolvedPath>;
    using AssetRouteResult   = core::Result<AssetRoute>;

    // AssetRouteTable 拥有 URI scheme 到本地根目录的映射和路径逃逸防护规则。
    class AssetRouteTable {
      public:
        void clear() noexcept;

        [[nodiscard]] AssetMountStatus   mountScheme(std::string scheme, std::filesystem::path root);
        [[nodiscard]] AssetRouteResult   routeRoot(std::string_view scheme) const;
        [[nodiscard]] AssetResolveResult resolve(AssetUri uri) const;

      private:
        std::unordered_map<std::string, std::filesystem::path> route_roots_;
    };

} // namespace delta::grfx::asset

#endif // DELTA_GRFX_ASSET_ASSET_ROUTE_TABLE_HPP
