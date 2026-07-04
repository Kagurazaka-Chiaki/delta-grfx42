#ifndef DELTA_GRFX_RHI_RESOURCE_BINDING_HPP
#define DELTA_GRFX_RHI_RESOURCE_BINDING_HPP

#include "core/result.hpp"
#include "core/types.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace delta::grfx::rhi {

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

} // namespace delta::grfx::rhi

#endif // DELTA_GRFX_RHI_RESOURCE_BINDING_HPP
