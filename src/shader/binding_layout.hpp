#ifndef DELTA_GRFX_SHADER_BINDING_LAYOUT_HPP
#define DELTA_GRFX_SHADER_BINDING_LAYOUT_HPP

#include "core/result.hpp"
#include "core/types.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace delta::grfx::shader {

    enum class ShaderResourceType {
        UniformBuffer,
        Texture2D,
        Sampler,
        CombinedTextureSampler,
    };

    enum class SampledTextureModel {
        Combined,
        Separate,
    };

    enum class ShaderStageMask : core::u32 {
        None     = 0,
        Vertex   = 1U << 0U,
        Fragment = 1U << 1U,
        All      = Vertex | Fragment,
    };

    [[nodiscard]] constexpr ShaderStageMask operator|(ShaderStageMask lhs, ShaderStageMask rhs) noexcept {
        return static_cast<ShaderStageMask>(static_cast<core::u32>(lhs) | static_cast<core::u32>(rhs));
    }

    [[nodiscard]] constexpr bool stageMaskContains(ShaderStageMask mask, ShaderStageMask stage) noexcept {
        return (static_cast<core::u32>(mask) & static_cast<core::u32>(stage)) != 0U;
    }

    // ShaderResourceLayout 描述 shader 的逻辑资源契约，不携带 OpenGL slot 或 Vulkan set/binding 策略。
    struct ShaderResource {
        std::string         name;
        ShaderResourceType  type                  = ShaderResourceType::UniformBuffer;
        ShaderStageMask     stages                = ShaderStageMask::None;
        SampledTextureModel sampled_texture_model = SampledTextureModel::Combined;
        std::string         paired_sampler_name;
    };

    struct ShaderResourceLayout {
        std::string                 name;
        std::vector<ShaderResource> resources;
    };

    struct OpenGLUniformBlockBinding {
        std::string     resource_name;
        std::string     glsl_name;
        core::u32       binding_slot = 0;
        ShaderStageMask stages       = ShaderStageMask::None;
    };

    struct OpenGLSampledTextureBinding {
        std::string         resource_name;
        std::string         glsl_name;
        core::u32           texture_unit = 0;
        ShaderStageMask     stages       = ShaderStageMask::None;
        SampledTextureModel model        = SampledTextureModel::Combined;
        std::string         sampler_resource_name;
    };

    struct OpenGLShaderBindingMap {
        std::string                              name;
        std::vector<OpenGLUniformBlockBinding>   uniform_blocks;
        std::vector<OpenGLSampledTextureBinding> sampled_textures;
    };

    enum class VulkanDescriptorType {
        UniformBuffer,
        SampledImage,
        Sampler,
        CombinedImageSampler,
    };

    struct VulkanDescriptorBinding {
        std::string          resource_name;
        VulkanDescriptorType descriptor_type = VulkanDescriptorType::UniformBuffer;
        core::u32            set             = 0;
        core::u32            binding         = 0;
        ShaderStageMask      stages          = ShaderStageMask::None;
    };

    struct VulkanDescriptorLayout {
        std::string                          name;
        std::vector<VulkanDescriptorBinding> bindings;
    };

    [[nodiscard]] inline core::Status validateShaderResourceLayout(ShaderResourceLayout const &layout) {
        if (layout.resources.empty()) {
            return core::fail(core::ErrorCode::InvalidArgument, "Shader resource layout has no resources.");
        }

        for (core::usize lhs_index = 0; lhs_index < layout.resources.size(); ++lhs_index) {
            ShaderResource const &lhs = layout.resources[lhs_index];
            if (lhs.name.empty()) {
                return core::fail(core::ErrorCode::InvalidArgument, "Shader resource name cannot be empty.");
            }

            if (lhs.type == ShaderResourceType::Texture2D &&
                lhs.sampled_texture_model == SampledTextureModel::Separate && lhs.paired_sampler_name.empty()) {
                return core::fail(
                    core::ErrorCode::InvalidArgument,
                    "Texture2D resource '" + lhs.name + "' has no paired sampler resource."
                );
            }

            for (core::usize rhs_index = lhs_index + 1U; rhs_index < layout.resources.size(); ++rhs_index) {
                ShaderResource const &rhs = layout.resources[rhs_index];
                if (lhs.name == rhs.name) {
                    return core::fail(
                        core::ErrorCode::InvalidArgument,
                        "Shader resource layout contains duplicate resource name '" + lhs.name + "'."
                    );
                }
            }
        }

        return {};
    }

    [[nodiscard]] inline core::Status validateOpenGLShaderBindingMap(OpenGLShaderBindingMap const &binding_map) {
        for (core::usize lhs_index = 0; lhs_index < binding_map.uniform_blocks.size(); ++lhs_index) {
            OpenGLUniformBlockBinding const &lhs = binding_map.uniform_blocks[lhs_index];
            if (lhs.resource_name.empty() || lhs.glsl_name.empty()) {
                return core::fail(core::ErrorCode::InvalidArgument, "OpenGL uniform block binding name is empty.");
            }
            for (core::usize rhs_index = lhs_index + 1U; rhs_index < binding_map.uniform_blocks.size(); ++rhs_index) {
                OpenGLUniformBlockBinding const &rhs = binding_map.uniform_blocks[rhs_index];
                if (lhs.binding_slot == rhs.binding_slot) {
                    return core::fail(
                        core::ErrorCode::InvalidArgument,
                        "OpenGL binding map contains duplicate uniform block slot."
                    );
                }
            }
        }

        for (core::usize lhs_index = 0; lhs_index < binding_map.sampled_textures.size(); ++lhs_index) {
            OpenGLSampledTextureBinding const &lhs = binding_map.sampled_textures[lhs_index];
            if (lhs.resource_name.empty() || lhs.glsl_name.empty()) {
                return core::fail(core::ErrorCode::InvalidArgument, "OpenGL sampled texture binding name is empty.");
            }
            if (lhs.model != SampledTextureModel::Combined) {
                return core::fail(
                    core::ErrorCode::InvalidArgument,
                    "OpenGL binding map only supports combined sampled textures."
                );
            }
            for (core::usize rhs_index = lhs_index + 1U; rhs_index < binding_map.sampled_textures.size();
                 ++rhs_index) {
                OpenGLSampledTextureBinding const &rhs = binding_map.sampled_textures[rhs_index];
                if (lhs.texture_unit == rhs.texture_unit) {
                    return core::fail(
                        core::ErrorCode::InvalidArgument,
                        "OpenGL binding map contains duplicate sampled texture unit."
                    );
                }
            }
        }

        return {};
    }

    [[nodiscard]] inline OpenGLSampledTextureBinding const *findOpenGLSampledTexture(
        OpenGLShaderBindingMap const &binding_map,
        std::string_view              resource_name
    ) noexcept {
        for (OpenGLSampledTextureBinding const &binding: binding_map.sampled_textures) {
            if (binding.resource_name == resource_name) {
                return &binding;
            }
        }
        return nullptr;
    }

    [[nodiscard]] inline OpenGLUniformBlockBinding const *findOpenGLUniformBlock(
        OpenGLShaderBindingMap const &binding_map,
        std::string_view              resource_name
    ) noexcept {
        for (OpenGLUniformBlockBinding const &binding: binding_map.uniform_blocks) {
            if (binding.resource_name == resource_name) {
                return &binding;
            }
        }
        return nullptr;
    }

    inline ShaderResourceLayout const kPrimitiveShaderResourceLayout{
        .name      = "primitive",
        .resources = {
                      {
                .name                  = "ViewUniformBlock",
                .type                  = ShaderResourceType::UniformBuffer,
                .stages                = ShaderStageMask::All,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      {
                .name                  = "PrimitiveUniformBlock",
                .type                  = ShaderResourceType::UniformBuffer,
                .stages                = ShaderStageMask::All,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      {
                .name                  = "base_color_texture",
                .type                  = ShaderResourceType::CombinedTextureSampler,
                .stages                = ShaderStageMask::Fragment,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      },
    };

    inline OpenGLShaderBindingMap const kPrimitiveOpenGLBindingMap{
        .name           = "primitive",
        .uniform_blocks = {
                           {
                .resource_name = "ViewUniformBlock",
                .glsl_name     = "ViewUniformBlock",
                .binding_slot  = 0,
                .stages        = ShaderStageMask::All,
            },
                           {
                .resource_name = "PrimitiveUniformBlock",
                .glsl_name     = "PrimitiveUniformBlock",
                .binding_slot  = 1,
                .stages        = ShaderStageMask::All,
            },
                           },
        .sampled_textures = {
                           {
                .resource_name         = "base_color_texture",
                .glsl_name             = "base_color_texture",
                .texture_unit          = 0,
                .stages                = ShaderStageMask::Fragment,
                .model                 = SampledTextureModel::Combined,
                .sampler_resource_name = {},
            },
                           },
    };

    inline constexpr core::u32 kPrimitiveBaseColorTextureOpenGLSlot       = 0;
    inline constexpr core::u32 kPrimitivePbrDiffuseIrradianceOpenGLSlot   = 1;
    inline constexpr core::u32 kPrimitivePbrMetallicRoughnessOpenGLSlot   = 2;
    inline constexpr core::u32 kPrimitivePbrEmissiveOpenGLSlot            = 3;
    inline constexpr core::u32 kPrimitivePbrOcclusionOpenGLSlot           = 4;
    inline constexpr core::u32 kPrimitivePbrNormalOpenGLSlot              = 5;
    inline constexpr core::u32 kPrimitivePbrSpecularPrefilteredOpenGLSlot = 6;
    inline constexpr core::u32 kPrimitivePbrSpecularBrdfOpenGLSlot        = 7;
    inline constexpr core::u32 kPrimitivePbrEnvironmentOpenGLSlot         = 2;

    inline ShaderResourceLayout const kPrimitivePbrShaderResourceLayout{
        .name      = "primitive-pbr",
        .resources = {
                      {
                .name                  = "ViewUniformBlock",
                .type                  = ShaderResourceType::UniformBuffer,
                .stages                = ShaderStageMask::All,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      {
                .name                  = "PrimitiveUniformBlock",
                .type                  = ShaderResourceType::UniformBuffer,
                .stages                = ShaderStageMask::All,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      {
                .name                  = "EnvironmentUniformBlock",
                .type                  = ShaderResourceType::UniformBuffer,
                .stages                = ShaderStageMask::Fragment,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      {
                .name                  = "base_color_texture",
                .type                  = ShaderResourceType::CombinedTextureSampler,
                .stages                = ShaderStageMask::Fragment,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      {
                .name                  = "diffuse_irradiance_cubemap",
                .type                  = ShaderResourceType::CombinedTextureSampler,
                .stages                = ShaderStageMask::Fragment,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      {
                .name                  = "metallic_roughness_texture",
                .type                  = ShaderResourceType::CombinedTextureSampler,
                .stages                = ShaderStageMask::Fragment,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      {
                .name                  = "emissive_texture",
                .type                  = ShaderResourceType::CombinedTextureSampler,
                .stages                = ShaderStageMask::Fragment,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      {
                .name                  = "occlusion_texture",
                .type                  = ShaderResourceType::CombinedTextureSampler,
                .stages                = ShaderStageMask::Fragment,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      {
                .name                  = "normal_texture",
                .type                  = ShaderResourceType::CombinedTextureSampler,
                .stages                = ShaderStageMask::Fragment,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      {
                .name                  = "specular_prefiltered_cubemap",
                .type                  = ShaderResourceType::CombinedTextureSampler,
                .stages                = ShaderStageMask::Fragment,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      {
                .name                  = "specular_brdf_lut",
                .type                  = ShaderResourceType::CombinedTextureSampler,
                .stages                = ShaderStageMask::Fragment,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      },
    };

    inline OpenGLShaderBindingMap const kPrimitivePbrOpenGLBindingMap{
        .name           = "primitive-pbr",
        .uniform_blocks = {
                           {
                .resource_name = "ViewUniformBlock",
                .glsl_name     = "ViewUniformBlock",
                .binding_slot  = 0,
                .stages        = ShaderStageMask::All,
            },
                           {
                .resource_name = "PrimitiveUniformBlock",
                .glsl_name     = "PrimitiveUniformBlock",
                .binding_slot  = 1,
                .stages        = ShaderStageMask::All,
            },
                           {
                .resource_name = "EnvironmentUniformBlock",
                .glsl_name     = "EnvironmentUniformBlock",
                .binding_slot  = kPrimitivePbrEnvironmentOpenGLSlot,
                .stages        = ShaderStageMask::Fragment,
            },
                           },
        .sampled_textures = {
                           {
                .resource_name         = "base_color_texture",
                .glsl_name             = "base_color_texture",
                .texture_unit          = kPrimitiveBaseColorTextureOpenGLSlot,
                .stages                = ShaderStageMask::Fragment,
                .model                 = SampledTextureModel::Combined,
                .sampler_resource_name = {},
            },
                           {
                .resource_name         = "diffuse_irradiance_cubemap",
                .glsl_name             = "diffuse_irradiance_cubemap",
                .texture_unit          = kPrimitivePbrDiffuseIrradianceOpenGLSlot,
                .stages                = ShaderStageMask::Fragment,
                .model                 = SampledTextureModel::Combined,
                .sampler_resource_name = {},
            },
                           {
                .resource_name         = "metallic_roughness_texture",
                .glsl_name             = "metallic_roughness_texture",
                .texture_unit          = kPrimitivePbrMetallicRoughnessOpenGLSlot,
                .stages                = ShaderStageMask::Fragment,
                .model                 = SampledTextureModel::Combined,
                .sampler_resource_name = {},
            },
                           {
                .resource_name         = "emissive_texture",
                .glsl_name             = "emissive_texture",
                .texture_unit          = kPrimitivePbrEmissiveOpenGLSlot,
                .stages                = ShaderStageMask::Fragment,
                .model                 = SampledTextureModel::Combined,
                .sampler_resource_name = {},
            },
                           {
                .resource_name         = "occlusion_texture",
                .glsl_name             = "occlusion_texture",
                .texture_unit          = kPrimitivePbrOcclusionOpenGLSlot,
                .stages                = ShaderStageMask::Fragment,
                .model                 = SampledTextureModel::Combined,
                .sampler_resource_name = {},
            },
                           {
                .resource_name         = "normal_texture",
                .glsl_name             = "normal_texture",
                .texture_unit          = kPrimitivePbrNormalOpenGLSlot,
                .stages                = ShaderStageMask::Fragment,
                .model                 = SampledTextureModel::Combined,
                .sampler_resource_name = {},
            },
                           {
                .resource_name         = "specular_prefiltered_cubemap",
                .glsl_name             = "specular_prefiltered_cubemap",
                .texture_unit          = kPrimitivePbrSpecularPrefilteredOpenGLSlot,
                .stages                = ShaderStageMask::Fragment,
                .model                 = SampledTextureModel::Combined,
                .sampler_resource_name = {},
            },
                           {
                .resource_name         = "specular_brdf_lut",
                .glsl_name             = "specular_brdf_lut",
                .texture_unit          = kPrimitivePbrSpecularBrdfOpenGLSlot,
                .stages                = ShaderStageMask::Fragment,
                .model                 = SampledTextureModel::Combined,
                .sampler_resource_name = {},
            },
                           },
    };

    inline OpenGLShaderBindingMap const kPrimitiveSlangOpenGLBindingMap{
        .name           = "primitive-slang",
        .uniform_blocks = {
                           {
                .resource_name = "ViewUniformBlock",
                .glsl_name     = "block_SLANG_ParameterGroup_ViewUniformBlock_0",
                .binding_slot  = 0,
                .stages        = ShaderStageMask::Vertex,
            },
                           {
                .resource_name = "PrimitiveUniformBlock",
                .glsl_name     = "block_SLANG_ParameterGroup_PrimitiveUniformBlock_0",
                .binding_slot  = 1,
                .stages        = ShaderStageMask::All,
            },
                           },
        .sampled_textures = {
                           {
                .resource_name         = "base_color_texture",
                .glsl_name             = "base_color_texture_0",
                .texture_unit          = kPrimitiveBaseColorTextureOpenGLSlot,
                .stages                = ShaderStageMask::Fragment,
                .model                 = SampledTextureModel::Combined,
                .sampler_resource_name = {},
            },
                           },
    };

    inline constexpr core::u32 kSkyboxTextureOpenGLSlot = 0;

    inline ShaderResourceLayout const kSkyboxShaderResourceLayout{
        .name      = "skybox",
        .resources = {
                      {
                .name                  = "skybox_texture",
                .type                  = ShaderResourceType::CombinedTextureSampler,
                .stages                = ShaderStageMask::Fragment,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            },
                      },
    };

    inline OpenGLShaderBindingMap const kSkyboxOpenGLBindingMap{
        .name             = "skybox",
        .uniform_blocks   = {},
        .sampled_textures = {
                             {
                .resource_name         = "skybox_texture",
                .glsl_name             = "skybox_texture",
                .texture_unit          = kSkyboxTextureOpenGLSlot,
                .stages                = ShaderStageMask::Fragment,
                .model                 = SampledTextureModel::Combined,
                .sampler_resource_name = {},
            },
                             },
    };

} // namespace delta::grfx::shader

#endif // DELTA_GRFX_SHADER_BINDING_LAYOUT_HPP
