#ifndef DELTA_GRFX_ASSET_ASSET_SERVER_HPP
#define DELTA_GRFX_ASSET_ASSET_SERVER_HPP

#include "asset/asset_id.hpp"
#include "asset/asset_route_table.hpp"
#include "asset/asset_uri.hpp"
#include "asset/builtin/provider.hpp"
#include "core/result.hpp"

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace delta::grfx::asset {

    struct AssetDirectoryEntry {
        std::string name;
        std::string relative_path;
        std::string uri;
        AssetId     id;
        bool        directory  = false;
        core::u64   size_bytes = 0;
    };

    struct AssetDirectoryList {
        std::string                      scheme;
        std::string                      relative_path;
        std::filesystem::path            root;
        std::vector<AssetDirectoryEntry> entries;
    };

    struct AssetTextAsset {
        AssetUri              uri;
        std::filesystem::path resolved_path;
        std::string           text;
    };

    using AssetDirectoryListResult = core::Result<AssetDirectoryList>;
    using AssetTextLoadResult      = core::Result<AssetTextAsset>;

    // AssetServer 是 asset 域的后端权威，拥有 URI 路由和资源请求解析规则。
    // 它不是生命周期 Subsystem，也不直接表达场景实体身份。
    class AssetServer {
      public:
        AssetServer() = default;

        void                           clear() noexcept;
        [[nodiscard]] AssetMountStatus mountScheme(std::string scheme, std::filesystem::path root);

        [[nodiscard]] AssetParseResult         parseUri(std::string_view uri) const;
        [[nodiscard]] AssetResolveResult       resolveUri(std::string_view uri) const;
        [[nodiscard]] AssetRouteResult         routeRoot(std::string_view scheme) const;
        [[nodiscard]] AssetDirectoryListResult listDirectory(
            std::string_view scheme,
            std::string_view relative_path = {}
        ) const;
        [[nodiscard]] AssetParseResult                     assetIdFor(std::string_view uri) const;
        [[nodiscard]] AssetTextLoadResult                  loadTextAsset(std::string_view uri) const;
        [[nodiscard]] builtin::BuiltinAssetProvider const &builtinAssets() const noexcept;

      private:
        AssetRouteTable               routes_;
        builtin::BuiltinAssetProvider builtin_provider_;
    };

} // namespace delta::grfx::asset

#endif // DELTA_GRFX_ASSET_ASSET_SERVER_HPP
