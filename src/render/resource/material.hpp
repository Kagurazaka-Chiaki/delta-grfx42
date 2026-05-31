#ifndef DELTA_GRFX_RENDER_RESOURCE_MATERIAL_HPP
#define DELTA_GRFX_RENDER_RESOURCE_MATERIAL_HPP

#include "asset/material/material_asset.hpp"
#include "asset/texture/texture_asset.hpp"
#include "core/types.hpp"
#include "math/vector.hpp"
#include "render/resource/pipeline.hpp"

#include <optional>

namespace delta::grfx::render {

    // MaterialHandle 是 render 语义层的 material 标识，不直接代表 descriptor set、uniform buffer 或纹理绑定。
    struct MaterialHandle {
        core::u32 id = 0;

        [[nodiscard]] bool isValid() const noexcept {
            return id != 0;
        }
    };

    // MaterialDesc 描述材质选择的 pipeline 与基础参数，后续 texture/binding 语义应在 material 层继续扩展。
    struct MaterialDesc {
        GraphicsPipelineHandle                         pipeline;
        math::Vec4                                     base_color{0.8F, 0.8F, 0.8F, 1.0F};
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
        asset::material::MaterialAlphaMode             alpha_mode                 = asset::material::MaterialAlphaMode::Opaque;
        float                                          alpha_cutoff               = 0.5F;
        bool                                           double_sided               = false;
    };

    [[nodiscard]] inline MaterialDesc materialDescFrom(asset::material::MaterialAsset const &asset) {
        return MaterialDesc{
            .pipeline                   = {},
            .base_color                 = asset.base_color,
            .base_color_texture         = asset.base_color_texture,
            .metallic_roughness_texture = asset.metallic_roughness_texture,
            .normal_texture             = asset.normal_texture,
            .occlusion_texture          = asset.occlusion_texture,
            .emissive_texture           = asset.emissive_texture,
            .metallic_factor            = asset.metallic_factor,
            .roughness_factor           = asset.roughness_factor,
            .normal_scale               = asset.normal_scale,
            .occlusion_strength         = asset.occlusion_strength,
            .emissive_factor            = asset.emissive_factor,
            .alpha_mode                 = asset.alpha_mode,
            .alpha_cutoff               = asset.alpha_cutoff,
            .double_sided               = asset.double_sided,
        };
    }

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_RESOURCE_MATERIAL_HPP
