#include "core/result.hpp"
#include "rhi/resource_binding.hpp"

#include <doctest/doctest.h>

#include <string>
#include <utility>
#include <vector>

namespace delta::grfx::rhi {
    namespace {

        [[nodiscard]] ShaderResource uniformResource(std::string name) {
            return ShaderResource{
                .name                  = std::move(name),
                .type                  = ShaderResourceType::UniformBuffer,
                .stages                = ShaderStageMask::All,
                .sampled_texture_model = SampledTextureModel::Combined,
                .paired_sampler_name   = {},
            };
        }

        [[nodiscard]] OpenGLUniformBlockBinding uniformBinding(
            std::string resource_name,
            core::u32   binding_slot
        ) {
            return OpenGLUniformBlockBinding{
                .resource_name = std::move(resource_name),
                .glsl_name     = "Block",
                .binding_slot  = binding_slot,
                .stages        = ShaderStageMask::All,
            };
        }

        [[nodiscard]] OpenGLSampledTextureBinding sampledTextureBinding(
            std::string resource_name,
            core::u32   texture_unit
        ) {
            return OpenGLSampledTextureBinding{
                .resource_name         = std::move(resource_name),
                .glsl_name             = "texture0",
                .texture_unit          = texture_unit,
                .stages                = ShaderStageMask::Fragment,
                .model                 = SampledTextureModel::Combined,
                .sampler_resource_name = {},
            };
        }

        TEST_CASE("Shader resource layout validates resources and duplicate names") {
            ShaderResourceLayout valid{
                .name      = "valid",
                .resources = {uniformResource("ViewUniformBlock")},
            };
            CHECK(core::ok(validateShaderResourceLayout(valid)));

            ShaderResourceLayout empty{
                .name      = "empty",
                .resources = {},
            };
            CHECK_FALSE(core::ok(validateShaderResourceLayout(empty)));

            ShaderResourceLayout duplicate{
                .name      = "duplicate",
                .resources = {
                              uniformResource("ViewUniformBlock"),
                              uniformResource("ViewUniformBlock"),
                              },
            };
            CHECK_FALSE(core::ok(validateShaderResourceLayout(duplicate)));
        }

        TEST_CASE("Shader resource layout validates separate texture sampler pairing") {
            ShaderResourceLayout missing_sampler{
                .name      = "missing-sampler",
                .resources = {
                              ShaderResource{
                        .name                  = "base_color_texture",
                        .type                  = ShaderResourceType::Texture2D,
                        .stages                = ShaderStageMask::Fragment,
                        .sampled_texture_model = SampledTextureModel::Separate,
                        .paired_sampler_name   = {},
                    },
                              },
            };
            CHECK_FALSE(core::ok(validateShaderResourceLayout(missing_sampler)));

            missing_sampler.resources[0].paired_sampler_name = "base_color_sampler";
            CHECK(core::ok(validateShaderResourceLayout(missing_sampler)));
        }

        TEST_CASE("OpenGL binding map validates duplicate slots and texture units") {
            OpenGLShaderBindingMap valid{
                .name             = "valid",
                .uniform_blocks   = {uniformBinding("ViewUniformBlock", 0)},
                .sampled_textures = {
                                     sampledTextureBinding("base_color_texture", 0),
                                     },
            };
            CHECK(core::ok(validateOpenGLShaderBindingMap(valid)));

            OpenGLShaderBindingMap duplicate_uniform_slot = valid;
            duplicate_uniform_slot.uniform_blocks.push_back(uniformBinding("PrimitiveUniformBlock", 0));
            CHECK_FALSE(core::ok(validateOpenGLShaderBindingMap(duplicate_uniform_slot)));

            OpenGLShaderBindingMap duplicate_texture_unit = valid;
            duplicate_texture_unit.sampled_textures.push_back(sampledTextureBinding("normal_texture", 0));
            CHECK_FALSE(core::ok(validateOpenGLShaderBindingMap(duplicate_texture_unit)));
        }

        TEST_CASE("OpenGL binding map finds bindings by resource name") {
            OpenGLShaderBindingMap binding_map{
                .name             = "find",
                .uniform_blocks   = {uniformBinding("ViewUniformBlock", 0)},
                .sampled_textures = {
                                     sampledTextureBinding("base_color_texture", 1),
                                     },
            };

            OpenGLUniformBlockBinding const *uniform =
                findOpenGLUniformBlock(binding_map, "ViewUniformBlock");
            CHECK(uniform != nullptr);
            if (uniform != nullptr) {
                CHECK(uniform->binding_slot == 0U);
            }
            CHECK(findOpenGLUniformBlock(binding_map, "MissingUniformBlock") == nullptr);

            OpenGLSampledTextureBinding const *texture =
                findOpenGLSampledTexture(binding_map, "base_color_texture");
            CHECK(texture != nullptr);
            if (texture != nullptr) {
                CHECK(texture->texture_unit == 1U);
            }
            CHECK(findOpenGLSampledTexture(binding_map, "missing_texture") == nullptr);
        }

    } // namespace
} // namespace delta::grfx::rhi
