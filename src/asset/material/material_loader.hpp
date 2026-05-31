#ifndef DELTA_GRFX_ASSET_MATERIAL_MATERIAL_LOADER_HPP
#define DELTA_GRFX_ASSET_MATERIAL_MATERIAL_LOADER_HPP

#include "asset/asset_uri.hpp"
#include "asset/material/material_asset.hpp"
#include "core/result.hpp"

#include <filesystem>
#include <string_view>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::asset::material {

    struct MaterialAssetLoad {
        AssetUri              uri;
        std::filesystem::path resolved_path;
        MaterialAsset         asset;
    };

    using MaterialAssetParseResult = core::Result<MaterialAsset>;
    using MaterialAssetLoadResult  = core::Result<MaterialAssetLoad>;

    [[nodiscard]] MaterialAssetParseResult parseMaterialAssetJson(std::string_view text);

    // MaterialAssetLoader 读取项目自定义 .material JSON，并转换为运行时统一材质结构。
    class MaterialAssetLoader {
      public:
        explicit MaterialAssetLoader(asset::AssetServer const &asset_server) noexcept;

        [[nodiscard]] MaterialAssetLoadResult load(std::string_view uri) const;

      private:
        asset::AssetServer const &asset_server_;
    };

} // namespace delta::grfx::asset::material

#endif // DELTA_GRFX_ASSET_MATERIAL_MATERIAL_LOADER_HPP
