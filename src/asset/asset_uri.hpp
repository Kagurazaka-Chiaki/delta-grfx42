#ifndef DELTA_GRFX_ASSET_ASSET_URI_HPP
#define DELTA_GRFX_ASSET_ASSET_URI_HPP

#include "asset/asset_id.hpp"
#include "core/result.hpp"

#include <string>
#include <string_view>

namespace delta::grfx::asset {

    // AssetScheme 表达 asset URI 的路由名前缀，并拥有 scheme 字符规则。
    struct AssetScheme {
        std::string value;

        [[nodiscard]] static core::Result<AssetScheme> parse(std::string_view scheme);
    };

    // AssetPath 表达 URI 内部的规范化相对路径，不表达本地文件系统绝对路径。
    struct AssetPath {
        std::string value;

        [[nodiscard]] static core::Result<AssetPath> parse(std::string_view path);
        [[nodiscard]] static core::Result<AssetPath> parseDirectory(std::string_view path);
    };

    // AssetUri 是稳定 asset 身份和可解析路径之间的桥接数据。
    struct AssetUri {
        std::string scheme;
        std::string path;
        std::string canonical_uri;
        AssetId     id;

        [[nodiscard]] static core::Result<AssetUri> parse(std::string_view uri);
    };

    using AssetSchemeParseResult = core::Result<AssetScheme>;
    using AssetPathParseResult   = core::Result<AssetPath>;
    using AssetParseResult       = core::Result<AssetUri>;

    [[nodiscard]] std::string canonicalAssetUri(std::string_view scheme, std::string_view path);

} // namespace delta::grfx::asset

#endif // DELTA_GRFX_ASSET_ASSET_URI_HPP
