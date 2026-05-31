#ifndef DELTA_GRFX_ASSET_MATERIAL_MATERIAL_ASSET_HPP
#define DELTA_GRFX_ASSET_MATERIAL_MATERIAL_ASSET_HPP

#include "asset/asset_id.hpp"
#include "asset/builtin/catalog.hpp"
#include "asset/texture/texture_asset.hpp"
#include "core/hash.hpp"
#include "math/vector.hpp"

#include <optional>
#include <string>
#include <utility>

namespace delta::grfx::asset::material {

    enum class MaterialAlphaMode {
        Opaque,
        Masked,
        Blend,
    };

    enum class BuiltinMaterialAssetKind {
        Default,
    };

    struct MaterialAssetRef {
        AssetId     asset_id{};
        std::string canonical_uri;
    };

    [[nodiscard]] inline bool operator==(MaterialAssetRef const &lhs, MaterialAssetRef const &rhs) {
        return lhs.asset_id == rhs.asset_id && lhs.canonical_uri == rhs.canonical_uri;
    }

    [[nodiscard]] inline MaterialAssetRef builtinDefaultMaterialAssetRef() {
        return {
            .asset_id      = AssetId{core::hashString64(asset::builtin::kDefaultMaterialUri)},
            .canonical_uri = std::string{asset::builtin::kDefaultMaterialUri},
        };
    }

    struct MaterialAsset {
        std::string                                    name                       = "Default";
        math::Vec4                                     base_color                 = {0.8F, 0.8F, 0.8F, 1.0F};
        std::optional<asset::texture::TextureAssetRef> base_color_texture         = std::nullopt;
        std::optional<asset::texture::TextureAssetRef> metallic_roughness_texture = std::nullopt;
        std::optional<asset::texture::TextureAssetRef> normal_texture             = std::nullopt;
        std::optional<asset::texture::TextureAssetRef> occlusion_texture          = std::nullopt;
        std::optional<asset::texture::TextureAssetRef> emissive_texture           = std::nullopt;
        float                                          metallic_factor            = 1.0F;
        float                                          roughness_factor           = 1.0F;
        float                                          normal_scale               = 1.0F;
        float                                          occlusion_strength         = 1.0F;
        math::Vec3                                     emissive_factor            = {};
        MaterialAlphaMode                              alpha_mode                 = MaterialAlphaMode::Opaque;
        float                                          alpha_cutoff               = 0.5F;
        bool                                           double_sided               = false;
    };

    [[nodiscard]] inline MaterialAsset makeBuiltinMaterialAsset(BuiltinMaterialAssetKind kind) {
        switch (kind) {
            case BuiltinMaterialAssetKind::Default:
                break;
        }

        return MaterialAsset{};
    }

    [[nodiscard]] inline MaterialAssetRef assetMaterialAssetRef(std::string canonical_uri, AssetId asset_id) {
        return {
            .asset_id      = asset_id,
            .canonical_uri = std::move(canonical_uri),
        };
    }

    [[nodiscard]] inline MaterialAssetRef assetMaterialAssetRef(std::string canonical_uri) {
        AssetId const asset_id{core::hashString64(canonical_uri)};
        return assetMaterialAssetRef(std::move(canonical_uri), asset_id);
    }

} // namespace delta::grfx::asset::material

#endif // DELTA_GRFX_ASSET_MATERIAL_MATERIAL_ASSET_HPP
