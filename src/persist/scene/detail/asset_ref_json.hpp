#ifndef DELTA_GRFX_PERSIST_SCENE_DETAIL_ASSET_REF_JSON_HPP
#define DELTA_GRFX_PERSIST_SCENE_DETAIL_ASSET_REF_JSON_HPP

#include "asset/material/material_asset.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/texture/texture_asset.hpp"
#include "core/result.hpp"

#include <string_view>

#include "io/json.hpp"

namespace delta::grfx::persist::scene {

    [[nodiscard]] core::Status readMaterialRef(
        io::json::Value const             &value,
        std::string_view                   context,
        asset::material::MaterialAssetRef &out
    );
    [[nodiscard]] core::Status readTextureRef(
        io::json::Value const           &value,
        std::string_view                 context,
        asset::texture::TextureAssetRef &out
    );
    [[nodiscard]] core::Status readStaticMeshRef(
        io::json::Value const           &value,
        std::string_view                 context,
        asset::mesh::StaticMeshAssetRef &out
    );

    [[nodiscard]] io::json::Value assetUriJson(std::string const &canonical_uri);
    [[nodiscard]] io::json::Value textureRefJson(asset::texture::TextureAssetRef const &texture);
    [[nodiscard]] io::json::Value staticMeshRefJson(asset::mesh::StaticMeshAssetRef const &mesh);

} // namespace delta::grfx::persist::scene

#endif // DELTA_GRFX_PERSIST_SCENE_DETAIL_ASSET_REF_JSON_HPP
