#include "asset/gltf/static_mesh/material.hpp"

#include "asset/texture/texture_asset.hpp"
#include "core/result.hpp"
#include "math/vector.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <utility>

#define TINYGLTF_NOEXCEPTION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include <tiny_gltf.h>

namespace delta::grfx::asset::gltf {
    namespace {

        [[nodiscard]] asset::material::MaterialAlphaMode alphaModeFrom(std::string const &alpha_mode) noexcept {
            if (alpha_mode == "MASK") {
                return asset::material::MaterialAlphaMode::Masked;
            }
            if (alpha_mode == "BLEND") {
                return asset::material::MaterialAlphaMode::Blend;
            }
            return asset::material::MaterialAlphaMode::Opaque;
        }

        [[nodiscard]] std::string glbImageTextureUri(std::string const &source_canonical_uri, core::usize image_index) {
            return source_canonical_uri + "#image=" + std::to_string(image_index);
        }

        [[nodiscard]] core::Result<std::optional<asset::texture::TextureAssetRef>> textureRefFromIndex(
            tinygltf::Model const &model,
            int                    texture_index,
            std::string const     &source_canonical_uri,
            std::string_view       usage_name
        ) {
            if (texture_index < 0) {
                return std::optional<asset::texture::TextureAssetRef>{};
            }
            if (source_canonical_uri.empty()) {
                return core::fail(
                    core::ErrorCode::InvalidArgument,
                    "GLB material references a " + std::string{usage_name} +
                        " texture but the source URI is unavailable."
                );
            }

            core::usize const texture_slot = static_cast<core::usize>(texture_index);
            if (texture_slot >= model.textures.size()) {
                return core::fail(
                    core::ErrorCode::ParseError,
                    "GLB material references an invalid " + std::string{usage_name} + " texture."
                );
            }

            int const image_index = model.textures[texture_slot].source;
            if (image_index < 0 || static_cast<core::usize>(image_index) >= model.images.size()) {
                return core::fail(
                    core::ErrorCode::ParseError,
                    "GLB " + std::string{usage_name} + " texture references an invalid image."
                );
            }

            return std::optional<asset::texture::TextureAssetRef>{
                asset::texture::assetTextureAssetRef(
                    glbImageTextureUri(source_canonical_uri, static_cast<core::usize>(image_index)),
                    coordinate::TextureVOrigin::Top
                )
            };
        }

        [[nodiscard]] core::Result<std::optional<asset::texture::TextureAssetRef>> pbrTextureRefFrom(
            tinygltf::Model const       &model,
            tinygltf::TextureInfo const &texture_info,
            std::string const           &source_canonical_uri,
            std::string_view             usage_name
        ) {
            return textureRefFromIndex(model, texture_info.index, source_canonical_uri, usage_name);
        }

        [[nodiscard]] core::Result<asset::mesh::StaticMeshMaterialSlot> materialSlotFrom(
            tinygltf::Model const    &model,
            tinygltf::Material const &source_material,
            core::usize               material_index,
            std::string const        &source_canonical_uri
        ) {
            std::string material_name =
                source_material.name.empty() ? "Material_" + std::to_string(material_index) : source_material.name;
            asset::material::MaterialAsset material   = makeDefaultGltfStaticMeshMaterial(material_name);
            std::vector<double> const     &base_color = source_material.pbrMetallicRoughness.baseColorFactor;
            if (base_color.size() == 4U) {
                material.base_color = math::Vec4{
                    static_cast<float>(base_color[0]),
                    static_cast<float>(base_color[1]),
                    static_cast<float>(base_color[2]),
                    static_cast<float>(base_color[3]),
                };
            } else {
                material.base_color = {1.0F, 1.0F, 1.0F, 1.0F};
            }

            core::Result<std::optional<asset::texture::TextureAssetRef>> const base_color_texture =
                pbrTextureRefFrom(
                    model,
                    source_material.pbrMetallicRoughness.baseColorTexture,
                    source_canonical_uri,
                    "base color"
                );
            if (!core::ok(base_color_texture)) {
                return core::fail(base_color_texture.error());
            }
            core::Result<std::optional<asset::texture::TextureAssetRef>> const metallic_roughness_texture =
                pbrTextureRefFrom(
                    model,
                    source_material.pbrMetallicRoughness.metallicRoughnessTexture,
                    source_canonical_uri,
                    "metallic-roughness"
                );
            if (!core::ok(metallic_roughness_texture)) {
                return core::fail(metallic_roughness_texture.error());
            }
            core::Result<std::optional<asset::texture::TextureAssetRef>> const normal_texture =
                textureRefFromIndex(model, source_material.normalTexture.index, source_canonical_uri, "normal");
            if (!core::ok(normal_texture)) {
                return core::fail(normal_texture.error());
            }
            core::Result<std::optional<asset::texture::TextureAssetRef>> const occlusion_texture =
                textureRefFromIndex(model, source_material.occlusionTexture.index, source_canonical_uri, "occlusion");
            if (!core::ok(occlusion_texture)) {
                return core::fail(occlusion_texture.error());
            }
            core::Result<std::optional<asset::texture::TextureAssetRef>> const emissive_texture =
                pbrTextureRefFrom(model, source_material.emissiveTexture, source_canonical_uri, "emissive");
            if (!core::ok(emissive_texture)) {
                return core::fail(emissive_texture.error());
            }

            if (source_material.emissiveFactor.size() == 3U) {
                material.emissive_factor = math::Vec3{
                    static_cast<float>(source_material.emissiveFactor[0]),
                    static_cast<float>(source_material.emissiveFactor[1]),
                    static_cast<float>(source_material.emissiveFactor[2]),
                };
            }

            material.alpha_mode                 = alphaModeFrom(source_material.alphaMode);
            material.base_color_texture         = *base_color_texture;
            material.metallic_roughness_texture = *metallic_roughness_texture;
            material.normal_texture             = *normal_texture;
            material.occlusion_texture          = *occlusion_texture;
            material.emissive_texture           = *emissive_texture;
            material.metallic_factor            = static_cast<float>(source_material.pbrMetallicRoughness.metallicFactor);
            material.roughness_factor           = static_cast<float>(source_material.pbrMetallicRoughness.roughnessFactor);
            material.normal_scale               = static_cast<float>(source_material.normalTexture.scale);
            material.occlusion_strength         = static_cast<float>(source_material.occlusionTexture.strength);
            material.alpha_cutoff               = static_cast<float>(source_material.alphaCutoff);
            material.double_sided               = source_material.doubleSided;

            return asset::mesh::StaticMeshMaterialSlot{
                .name             = material.name,
                .default_material = std::move(material),
            };
        }

    } // namespace

    asset::material::MaterialAsset makeDefaultGltfStaticMeshMaterial(std::string name) {
        asset::material::MaterialAsset material =
            asset::material::makeBuiltinMaterialAsset(asset::material::BuiltinMaterialAssetKind::Default);
        material.name = std::move(name);
        return material;
    }

    GltfStaticMeshMaterialSlotsResult cookGltfStaticMeshMaterialSlots(
        tinygltf::Model const &model,
        std::string const     &source_canonical_uri
    ) {
        std::vector<asset::mesh::StaticMeshMaterialSlot> slots;
        slots.reserve(model.materials.size());
        for (core::usize index = 0; index < model.materials.size(); ++index) {
            core::Result<asset::mesh::StaticMeshMaterialSlot> slot =
                materialSlotFrom(model, model.materials[index], index, source_canonical_uri);
            if (!core::ok(slot)) {
                return core::fail(slot.error());
            }
            slots.push_back(std::move(*slot));
        }
        return slots;
    }

    core::Result<core::usize> resolveGltfStaticMeshMaterialSlotIndex(
        int                                               material_id,
        core::usize                                       material_count,
        std::vector<asset::mesh::StaticMeshMaterialSlot> &slots,
        std::optional<core::usize>                       &default_slot_index
    ) {
        if (material_id >= 0) {
            core::usize const index = static_cast<core::usize>(material_id);
            if (index >= material_count) {
                return core::fail(core::ErrorCode::ParseError, "GLB static mesh primitive references an invalid material.");
            }
            return index;
        }

        if (!default_slot_index.has_value()) {
            default_slot_index = slots.size();
            slots.push_back(asset::mesh::StaticMeshMaterialSlot{
                .name             = "Default",
                .default_material = makeDefaultGltfStaticMeshMaterial(),
            });
        }
        return *default_slot_index;
    }

} // namespace delta::grfx::asset::gltf
