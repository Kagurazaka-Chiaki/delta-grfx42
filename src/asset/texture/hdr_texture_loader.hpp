#ifndef DELTA_GRFX_ASSET_TEXTURE_HDR_TEXTURE_LOADER_HPP
#define DELTA_GRFX_ASSET_TEXTURE_HDR_TEXTURE_LOADER_HPP

#include "asset/asset_uri.hpp"
#include "core/result.hpp"
#include "math/vector.hpp"

#include <filesystem>
#include <string_view>
#include <vector>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::asset::texture {

    struct HdrTextureAsset {
        AssetUri                uri;
        std::filesystem::path   resolved_path;
        core::i32               width  = 0;
        core::i32               height = 0;
        std::vector<math::Vec3> pixels;

        [[nodiscard]] bool isValid() const noexcept {
            return width > 0 && height > 0 &&
                   pixels.size() == static_cast<core::usize>(width) * static_cast<core::usize>(height);
        }
    };

    using HdrTextureAssetLoadResult = core::Result<HdrTextureAsset>;

    class HdrTextureAssetLoader {
      public:
        explicit HdrTextureAssetLoader(asset::AssetServer const &asset_server) noexcept;

        [[nodiscard]] HdrTextureAssetLoadResult load(std::string_view uri) const;

      private:
        asset::AssetServer const &asset_server_;
    };

} // namespace delta::grfx::asset::texture

#endif // DELTA_GRFX_ASSET_TEXTURE_HDR_TEXTURE_LOADER_HPP
