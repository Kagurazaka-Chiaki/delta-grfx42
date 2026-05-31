#ifndef DELTA_GRFX_ASSET_TEXTURE_TEXTURE_ASSET_HPP
#define DELTA_GRFX_ASSET_TEXTURE_TEXTURE_ASSET_HPP

#include "asset/asset_id.hpp"
#include "asset/asset_uri.hpp"
#include "core/hash.hpp"
#include "core/types.hpp"

#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "coordinate/texture.hpp"
#include "image/pixel_format.hpp"

namespace delta::grfx::asset::texture {

    struct TextureAssetRef {
        AssetId                    asset_id{};
        std::string                canonical_uri;
        coordinate::TextureVOrigin v_origin = coordinate::TextureVOrigin::Top;
    };

    [[nodiscard]] inline bool operator==(TextureAssetRef const &lhs, TextureAssetRef const &rhs) {
        return lhs.asset_id == rhs.asset_id && lhs.canonical_uri == rhs.canonical_uri && lhs.v_origin == rhs.v_origin;
    }

    [[nodiscard]] inline std::string textureAssetCacheKey(
        std::string_view           canonical_uri,
        coordinate::TextureVOrigin v_origin
    ) {
        std::string key{canonical_uri};
        key += "#v_origin=";
        key += coordinate::textureVOriginName(v_origin);
        return key;
    }

    [[nodiscard]] inline std::string textureAssetCacheKey(TextureAssetRef const &texture) {
        return textureAssetCacheKey(texture.canonical_uri, texture.v_origin);
    }

    [[nodiscard]] inline TextureAssetRef assetTextureAssetRef(
        std::string                canonical_uri,
        AssetId                    asset_id,
        coordinate::TextureVOrigin v_origin
    ) {
        return {
            .asset_id      = asset_id,
            .canonical_uri = std::move(canonical_uri),
            .v_origin      = v_origin,
        };
    }

    [[nodiscard]] inline TextureAssetRef assetTextureAssetRef(
        std::string                canonical_uri,
        coordinate::TextureVOrigin v_origin
    ) {
        AssetId const asset_id{core::hashString64(textureAssetCacheKey(canonical_uri, v_origin))};
        return assetTextureAssetRef(std::move(canonical_uri), asset_id, v_origin);
    }

    struct TextureAsset {
        AssetUri              uri;
        std::filesystem::path resolved_path;
        core::i32             width  = 0;
        core::i32             height = 0;
        image::PixelFormat    format = image::PixelFormat::R8G8B8A8Srgb;
        std::vector<core::u8> pixels;

        [[nodiscard]] bool isValid() const noexcept {
            return width > 0 && height > 0 &&
                   pixels.size() ==
                       static_cast<core::usize>(width) * static_cast<core::usize>(height) * 4U;
        }
    };

} // namespace delta::grfx::asset::texture

#endif // DELTA_GRFX_ASSET_TEXTURE_TEXTURE_ASSET_HPP
