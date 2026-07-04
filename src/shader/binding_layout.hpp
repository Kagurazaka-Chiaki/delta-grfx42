#ifndef DELTA_GRFX_SHADER_BINDING_LAYOUT_HPP
#define DELTA_GRFX_SHADER_BINDING_LAYOUT_HPP

#include "core/types.hpp"
#include "rhi/resource_binding.hpp"

namespace delta::grfx::shader {

    using rhi::findOpenGLSampledTexture;
    using rhi::findOpenGLUniformBlock;
    using rhi::OpenGLSampledTextureBinding;
    using rhi::OpenGLShaderBindingMap;
    using rhi::OpenGLUniformBlockBinding;
    using rhi::SampledTextureModel;
    using rhi::ShaderResource;
    using rhi::ShaderResourceLayout;
    using rhi::ShaderResourceType;
    using rhi::ShaderStageMask;
    using rhi::stageMaskContains;
    using rhi::validateOpenGLShaderBindingMap;
    using rhi::validateShaderResourceLayout;
    using rhi::VulkanDescriptorBinding;
    using rhi::VulkanDescriptorLayout;
    using rhi::VulkanDescriptorType;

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
