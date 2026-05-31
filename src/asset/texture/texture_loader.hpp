#ifndef DELTA_GRFX_ASSET_TEXTURE_TEXTURE_LOADER_HPP
#define DELTA_GRFX_ASSET_TEXTURE_TEXTURE_LOADER_HPP

#include "asset/texture/texture_asset.hpp"
#include "core/result.hpp"

#include <string_view>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::asset::texture {

    using TextureAssetLoadResult = core::Result<TextureAsset>;

    struct TextureAssetLoadOptions {
        coordinate::TextureVOrigin desired_v_origin = coordinate::TextureVOrigin::Top;
    };

    // TextureAssetLoader 只负责 CPU 侧图像解码；GPU texture lifetime 属于 render/RHI。
    class TextureAssetLoader {
      public:
        explicit TextureAssetLoader(asset::AssetServer const &asset_server) noexcept;

        [[nodiscard]] TextureAssetLoadResult load(std::string_view uri) const;
        [[nodiscard]] TextureAssetLoadResult load(
            std::string_view        uri,
            TextureAssetLoadOptions options
        ) const;
        [[nodiscard]] TextureAssetLoadResult load(TextureAssetRef const &texture) const;

      private:
        asset::AssetServer const &asset_server_;
    };

} // namespace delta::grfx::asset::texture

#endif // DELTA_GRFX_ASSET_TEXTURE_TEXTURE_LOADER_HPP
