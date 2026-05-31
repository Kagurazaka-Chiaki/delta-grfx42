#ifndef DELTA_GRFX_ASSET_BUILTIN_PROVIDER_HPP
#define DELTA_GRFX_ASSET_BUILTIN_PROVIDER_HPP

#include "asset/asset_uri.hpp"
#include "asset/material/material_asset.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "core/result.hpp"

#include <string>

namespace delta::grfx::asset::builtin {

    struct BuiltinTextAsset {
        AssetUri    uri;
        std::string text;
    };

    using BuiltinTextAssetLoadResult  = core::Result<BuiltinTextAsset>;
    using BuiltinStaticMeshLoadResult = core::Result<mesh::StaticMeshAsset>;
    using BuiltinMaterialAssetResult  = core::Result<material::MaterialAsset>;

    // BuiltinAssetProvider 解析 builtin:// 虚拟资产，不把内置资源伪装成本地文件路径。
    class BuiltinAssetProvider {
      public:
        [[nodiscard]] bool owns(AssetUri const &uri) const noexcept;

        [[nodiscard]] BuiltinTextAssetLoadResult  loadTextAsset(AssetUri uri) const;
        [[nodiscard]] BuiltinStaticMeshLoadResult loadStaticMeshAsset(AssetUri const &uri) const;
        [[nodiscard]] BuiltinMaterialAssetResult  loadMaterialAsset(AssetUri const &uri) const;
    };

} // namespace delta::grfx::asset::builtin

#endif // DELTA_GRFX_ASSET_BUILTIN_PROVIDER_HPP
