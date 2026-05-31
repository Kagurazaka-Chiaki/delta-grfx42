#ifndef DELTA_GRFX_ASSET_REFLECTION_HPP
#define DELTA_GRFX_ASSET_REFLECTION_HPP

#include "asset/asset_id.hpp"
#include "asset/material/material_asset.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/model/model_asset.hpp"
#include "asset/texture/texture_asset.hpp"
#include "core/reflection.hpp"

#include <string_view>

#include "coordinate/space.hpp"

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::asset::AssetId> {
    static constexpr std::string_view kName = "delta.grfx.asset.AssetId";

    static inline auto const kFields = fieldList(memberField<&delta::grfx::asset::AssetId::value>("value"));
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::coordinate::WorldSpaceId> {
    static constexpr std::string_view kName = "delta.grfx.coordinate.WorldSpaceId";
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::coordinate::TextureVOrigin> {
    static constexpr std::string_view kName = "delta.grfx.coordinate.TextureVOrigin";
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::asset::mesh::BuiltinStaticMeshAssetKind> {
    static constexpr std::string_view kName = "delta.grfx.asset.mesh.BuiltinStaticMeshAssetKind";
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::asset::mesh::StaticMeshAssetRefKind> {
    static constexpr std::string_view kName = "delta.grfx.asset.mesh.StaticMeshAssetRefKind";
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::asset::mesh::StaticMeshAssetRef> {
    static constexpr std::string_view kName = "delta.grfx.asset.mesh.StaticMeshAssetRef";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::asset::mesh::StaticMeshAssetRef::kind>("kind"),
        memberField<&delta::grfx::asset::mesh::StaticMeshAssetRef::builtin>("builtin"),
        memberField<&delta::grfx::asset::mesh::StaticMeshAssetRef::source_space>("source_space"),
        memberField<&delta::grfx::asset::mesh::StaticMeshAssetRef::target_space>("target_space"),
        memberField<&delta::grfx::asset::mesh::StaticMeshAssetRef::asset_id>("asset_id"),
        memberField<&delta::grfx::asset::mesh::StaticMeshAssetRef::canonical_uri>("canonical_uri")
    );
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::asset::material::MaterialAssetRef> {
    static constexpr std::string_view kName = "delta.grfx.asset.material.MaterialAssetRef";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::asset::material::MaterialAssetRef::asset_id>("asset_id"),
        memberField<&delta::grfx::asset::material::MaterialAssetRef::canonical_uri>("canonical_uri")
    );
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::asset::texture::TextureAssetRef> {
    static constexpr std::string_view kName = "delta.grfx.asset.texture.TextureAssetRef";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::asset::texture::TextureAssetRef::asset_id>("asset_id"),
        memberField<&delta::grfx::asset::texture::TextureAssetRef::canonical_uri>("canonical_uri"),
        memberField<&delta::grfx::asset::texture::TextureAssetRef::v_origin>("v_origin")
    );
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::asset::model::ModelAssetRef> {
    static constexpr std::string_view kName = "delta.grfx.asset.model.ModelAssetRef";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::asset::model::ModelAssetRef::asset_id>("asset_id"),
        memberField<&delta::grfx::asset::model::ModelAssetRef::canonical_uri>("canonical_uri")
    );
};

#endif // DELTA_GRFX_ASSET_REFLECTION_HPP
