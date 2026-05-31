#ifndef DELTA_GRFX_ASSET_SOURCE_ASSET_SOURCE_ID_HPP
#define DELTA_GRFX_ASSET_SOURCE_ASSET_SOURCE_ID_HPP

#include "core/hash.hpp"
#include "core/types.hpp"

#include <string>
#include <string_view>
#include <utility>

namespace delta::grfx::asset::source {

    // AssetSourceId 是 AI-first asset pipeline 的源文件身份，不表达 cooked product 身份。
    struct AssetSourceId {
        core::u64   stable_id = 0;
        std::string canonical_uri;
    };

    [[nodiscard]] inline AssetSourceId assetSourceId(std::string canonical_uri) {
        return AssetSourceId{
            .stable_id     = core::hashString64(canonical_uri),
            .canonical_uri = std::move(canonical_uri),
        };
    }

    [[nodiscard]] inline bool isValid(AssetSourceId const &source) noexcept {
        return source.stable_id != 0 && !source.canonical_uri.empty();
    }

    [[nodiscard]] inline bool operator==(AssetSourceId const &lhs, AssetSourceId const &rhs) noexcept {
        return lhs.stable_id == rhs.stable_id && lhs.canonical_uri == rhs.canonical_uri;
    }

} // namespace delta::grfx::asset::source

#endif // DELTA_GRFX_ASSET_SOURCE_ASSET_SOURCE_ID_HPP
