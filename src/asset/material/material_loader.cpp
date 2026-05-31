#include "asset/material/material_loader.hpp"

#include "asset/asset_server.hpp"
#include "asset/material/material_asset.hpp"
#include "core/result.hpp"
#include "math/vector.hpp"

#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "coordinate/texture.hpp"
#include "io/json.hpp"

namespace delta::grfx::asset::material {
    namespace {

        namespace json_io = delta::grfx::io::json;
        using Json        = json_io::Value;

        [[nodiscard]] core::Result<MaterialAlphaMode> parseAlphaMode(std::string_view text) {
            if (text == "opaque") {
                return MaterialAlphaMode::Opaque;
            }
            if (text == "masked") {
                return MaterialAlphaMode::Masked;
            }
            if (text == "blend") {
                return MaterialAlphaMode::Blend;
            }

            return core::fail(core::ErrorCode::ParseError, "Material alpha_mode must be 'opaque', 'masked', or 'blend'.");
        }

        [[nodiscard]] core::Result<math::Vec4> parseBaseColor(Json const &json) {
            if (!json.is_array() || json.size() != 4U) {
                return core::fail(core::ErrorCode::ParseError, "Material base_color must be an array with 4 numbers.");
            }

            std::array<float, 4> values{};
            for (std::size_t index = 0; index < values.size(); ++index) {
                core::Status const status = json_io::readFloat(
                    json[index],
                    "Material base_color[" + std::to_string(index) + "]",
                    values[index]
                );
                if (!core::ok(status)) {
                    return core::fail(status.error());
                }
            }

            return math::Vec4{values[0], values[1], values[2], values[3]};
        }

        [[nodiscard]] core::Result<math::Vec3> parseVec3(Json const &json, std::string_view name) {
            if (!json.is_array() || json.size() != 3U) {
                return core::fail(core::ErrorCode::ParseError, std::string{name} + " must be an array with 3 numbers.");
            }

            std::array<float, 3> values{};
            for (std::size_t index = 0; index < values.size(); ++index) {
                core::Status const status = json_io::readFloat(
                    json[index],
                    std::string{name} + "[" + std::to_string(index) + "]",
                    values[index]
                );
                if (!core::ok(status)) {
                    return core::fail(status.error());
                }
            }

            return math::Vec3{values[0], values[1], values[2]};
        }

        [[nodiscard]] core::Result<float> parseMaterialFactor(Json const &json, std::string_view name) {
            float              value  = 0.0F;
            core::Status const status = json_io::readFloat(json, name, value);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            return value;
        }

        [[nodiscard]] core::Result<asset::texture::TextureAssetRef> parseMaterialTexture(
            Json const      &json,
            std::string_view field_name
        ) {
            std::string const label  = "Material " + std::string{field_name};
            core::Status      status = json_io::requireObject(json, label);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }

            json_io::JsonObjectView texture{json, label};
            std::string             uri;
            status = texture.requiredString("uri", uri);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }

            std::string v_origin_text;
            status = texture.requiredString("v_origin", v_origin_text);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }

            std::optional<coordinate::TextureVOrigin> const v_origin =
                coordinate::parseTextureVOrigin(v_origin_text);
            if (!v_origin.has_value()) {
                return core::fail(
                    core::ErrorCode::ParseError,
                    label + ".v_origin must be 'top' or 'bottom'."
                );
            }

            return asset::texture::assetTextureAssetRef(std::move(uri), *v_origin);
        }

    } // namespace

    MaterialAssetParseResult parseMaterialAssetJson(std::string_view text) {
        core::Result<json_io::JsonReader> const reader = json_io::JsonReader::parseObject(text, "Material");
        if (!core::ok(reader)) {
            return core::fail(reader.error());
        }
        json_io::JsonObjectView const root = reader->root();

        MaterialAsset asset{};

        core::Status status = root.optionalString("name", asset.name);
        if (!core::ok(status)) {
            return core::fail(status.error());
        }

        Json const *base_color_json = root.optionalField("base_color");
        if (base_color_json != nullptr) {
            core::Result<math::Vec4> const base_color = parseBaseColor(*base_color_json);
            if (!core::ok(base_color)) {
                return core::fail(base_color.error());
            }
            asset.base_color = *base_color;
        }

        Json const *alpha_mode_json = root.optionalField("alpha_mode");
        if (alpha_mode_json != nullptr) {
            std::string alpha_mode_text;
            status = json_io::readString(*alpha_mode_json, "Material alpha_mode", alpha_mode_text);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            core::Result<MaterialAlphaMode> const alpha_mode = parseAlphaMode(alpha_mode_text);
            if (!core::ok(alpha_mode)) {
                return core::fail(alpha_mode.error());
            }
            asset.alpha_mode = *alpha_mode;
        }

        Json const *metallic_factor_json = root.optionalField("metallic_factor");
        if (metallic_factor_json != nullptr) {
            core::Result<float> const metallic_factor = parseMaterialFactor(
                *metallic_factor_json,
                "Material metallic_factor"
            );
            if (!core::ok(metallic_factor)) {
                return core::fail(metallic_factor.error());
            }
            asset.metallic_factor = *metallic_factor;
        }

        Json const *roughness_factor_json = root.optionalField("roughness_factor");
        if (roughness_factor_json != nullptr) {
            core::Result<float> const roughness_factor = parseMaterialFactor(
                *roughness_factor_json,
                "Material roughness_factor"
            );
            if (!core::ok(roughness_factor)) {
                return core::fail(roughness_factor.error());
            }
            asset.roughness_factor = *roughness_factor;
        }

        Json const *normal_scale_json = root.optionalField("normal_scale");
        if (normal_scale_json != nullptr) {
            core::Result<float> const normal_scale = parseMaterialFactor(
                *normal_scale_json,
                "Material normal_scale"
            );
            if (!core::ok(normal_scale)) {
                return core::fail(normal_scale.error());
            }
            asset.normal_scale = *normal_scale;
        }

        Json const *occlusion_strength_json = root.optionalField("occlusion_strength");
        if (occlusion_strength_json != nullptr) {
            core::Result<float> const occlusion_strength = parseMaterialFactor(
                *occlusion_strength_json,
                "Material occlusion_strength"
            );
            if (!core::ok(occlusion_strength)) {
                return core::fail(occlusion_strength.error());
            }
            asset.occlusion_strength = *occlusion_strength;
        }

        Json const *alpha_cutoff_json = root.optionalField("alpha_cutoff");
        if (alpha_cutoff_json != nullptr) {
            core::Result<float> const alpha_cutoff = parseMaterialFactor(
                *alpha_cutoff_json,
                "Material alpha_cutoff"
            );
            if (!core::ok(alpha_cutoff)) {
                return core::fail(alpha_cutoff.error());
            }
            asset.alpha_cutoff = *alpha_cutoff;
        }

        status = root.optionalBool("double_sided", asset.double_sided);
        if (!core::ok(status)) {
            return core::fail(status.error());
        }

        Json const *emissive_factor_json = root.optionalField("emissive_factor");
        if (emissive_factor_json != nullptr) {
            core::Result<math::Vec3> const emissive_factor = parseVec3(
                *emissive_factor_json,
                "Material emissive_factor"
            );
            if (!core::ok(emissive_factor)) {
                return core::fail(emissive_factor.error());
            }
            asset.emissive_factor = *emissive_factor;
        }

        Json const *base_color_texture_json = root.optionalField("base_color_texture");
        if (base_color_texture_json != nullptr) {
            core::Result<asset::texture::TextureAssetRef> const base_color_texture = parseMaterialTexture(
                *base_color_texture_json,
                "base_color_texture"
            );
            if (!core::ok(base_color_texture)) {
                return core::fail(base_color_texture.error());
            }
            asset.base_color_texture = *base_color_texture;
        }

        Json const *metallic_roughness_texture_json = root.optionalField("metallic_roughness_texture");
        if (metallic_roughness_texture_json != nullptr) {
            core::Result<asset::texture::TextureAssetRef> const metallic_roughness_texture = parseMaterialTexture(
                *metallic_roughness_texture_json,
                "metallic_roughness_texture"
            );
            if (!core::ok(metallic_roughness_texture)) {
                return core::fail(metallic_roughness_texture.error());
            }
            asset.metallic_roughness_texture = *metallic_roughness_texture;
        }

        Json const *normal_texture_json = root.optionalField("normal_texture");
        if (normal_texture_json != nullptr) {
            core::Result<asset::texture::TextureAssetRef> const normal_texture = parseMaterialTexture(
                *normal_texture_json,
                "normal_texture"
            );
            if (!core::ok(normal_texture)) {
                return core::fail(normal_texture.error());
            }
            asset.normal_texture = *normal_texture;
        }

        Json const *occlusion_texture_json = root.optionalField("occlusion_texture");
        if (occlusion_texture_json != nullptr) {
            core::Result<asset::texture::TextureAssetRef> const occlusion_texture = parseMaterialTexture(
                *occlusion_texture_json,
                "occlusion_texture"
            );
            if (!core::ok(occlusion_texture)) {
                return core::fail(occlusion_texture.error());
            }
            asset.occlusion_texture = *occlusion_texture;
        }

        Json const *emissive_texture_json = root.optionalField("emissive_texture");
        if (emissive_texture_json != nullptr) {
            core::Result<asset::texture::TextureAssetRef> const emissive_texture = parseMaterialTexture(
                *emissive_texture_json,
                "emissive_texture"
            );
            if (!core::ok(emissive_texture)) {
                return core::fail(emissive_texture.error());
            }
            asset.emissive_texture = *emissive_texture;
        }

        return asset;
    }

    MaterialAssetLoader::MaterialAssetLoader(asset::AssetServer const &asset_server) noexcept
        : asset_server_{asset_server} {
    }

    MaterialAssetLoadResult MaterialAssetLoader::load(std::string_view uri) const {
        AssetParseResult parse_result = asset_server_.parseUri(uri);
        if (!core::ok(parse_result)) {
            return core::fail(std::move(parse_result.error()));
        }

        if (asset_server_.builtinAssets().owns(*parse_result)) {
            auto material = asset_server_.builtinAssets().loadMaterialAsset(*parse_result);
            if (!core::ok(material)) {
                return core::fail(std::move(material.error()));
            }

            return MaterialAssetLoad{
                .uri           = std::move(*parse_result),
                .resolved_path = {},
                .asset         = std::move(*material),
            };
        }

        AssetTextLoadResult text_asset = asset_server_.loadTextAsset(uri);
        if (!core::ok(text_asset)) {
            return core::fail(text_asset.error());
        }

        if (text_asset->resolved_path.extension() != ".material") {
            return core::fail(core::ErrorCode::UnsupportedFormat, "Material asset format is not supported.");
        }

        MaterialAssetParseResult material = parseMaterialAssetJson(text_asset->text);
        if (!core::ok(material)) {
            return core::fail(material.error());
        }

        return MaterialAssetLoad{
            .uri           = std::move(text_asset->uri),
            .resolved_path = std::move(text_asset->resolved_path),
            .asset         = std::move(*material),
        };
    }

} // namespace delta::grfx::asset::material
