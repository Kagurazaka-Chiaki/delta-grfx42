#ifndef DELTA_GRFX_ASSET_MESH_STATIC_MESH_LOADER_HPP
#define DELTA_GRFX_ASSET_MESH_STATIC_MESH_LOADER_HPP

#include "asset/asset_uri.hpp"
#include "asset/mesh/import_transform.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "core/result.hpp"

#include <filesystem>
#include <string_view>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::asset::mesh {

    struct StaticMeshAssetLoad {
        AssetUri              uri;
        std::filesystem::path resolved_path;
        StaticMeshAsset       asset;
    };

    using StaticMeshAssetLoadResult = core::Result<StaticMeshAssetLoad>;

    struct StaticMeshAssetLoadOptions {
        StaticMeshImportTransform obj_transform = staticMeshImportTransform(
            coordinate::WorldSpaceId::DefaultWorld,
            coordinate::WorldSpaceId::DefaultWorld
        );
    };

    // StaticMeshAssetLoader 封装静态网格资产格式识别和导入策略，不拥有 asset 路由。
    class StaticMeshAssetLoader {
      public:
        explicit StaticMeshAssetLoader(asset::AssetServer const &asset_server) noexcept;

        [[nodiscard]] StaticMeshAssetLoadResult load(std::string_view uri) const;
        [[nodiscard]] StaticMeshAssetLoadResult load(StaticMeshAssetRef const &static_mesh) const;
        [[nodiscard]] StaticMeshAssetLoadResult load(
            std::string_view           uri,
            StaticMeshAssetLoadOptions options
        ) const;

      private:
        asset::AssetServer const &asset_server_;
    };

} // namespace delta::grfx::asset::mesh

#endif // DELTA_GRFX_ASSET_MESH_STATIC_MESH_LOADER_HPP
