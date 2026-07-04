#include "shader/binding_layout.hpp"
#include "shader/glsl_compiler.hpp"
#include "shader/glsl_toolchain.hpp"
#include "shader/source.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <ios>
#include <string>

namespace delta::grfx::shader {
    namespace {

        [[nodiscard]] std::filesystem::path testRoot() {
            return std::filesystem::temp_directory_path() / "delta_grfx_glsl_compiler_tests";
        }

        TEST_CASE("GLSL compiler helper exposes stable default paths") {
            CHECK(defaultGlslOutputDirectory().filename() == "delta_grfx_shader_cache");
            CHECK(!defaultGlslCompilerExecutablePath().empty());
            CHECK(glslStageOption(ShaderStage::Vertex) == "vertex");
            CHECK(glslStageOption(ShaderStage::Fragment) == "fragment");
            CHECK(glslStageOption(ShaderStage::Compute) == "compute");
        }

        TEST_CASE("GLSL compiler helper derives SPIR-V output path from desc") {
            GlslCompileDesc const desc{
                .source_path      = std::filesystem::path{"content/shaders/primitive.frag.glsl"},
                .stage            = ShaderStage::Fragment,
                .output_directory = std::filesystem::path{"cache"},
                .executable_path  = {},
            };

            std::filesystem::path const output_path = glslSpirvOutputPath(desc);

            CHECK(output_path.parent_path() == std::filesystem::path{"cache"});
            CHECK(output_path.filename() == "primitive_frag.fragment.spv");
        }

        TEST_CASE("shader resource layout validates logical resource policy") {
            CHECK(core::ok(validateShaderResourceLayout(kPrimitiveShaderResourceLayout)));
            CHECK(core::ok(validateOpenGLShaderBindingMap(kPrimitiveOpenGLBindingMap)));
            CHECK(core::ok(validateShaderResourceLayout(kPrimitivePbrShaderResourceLayout)));
            CHECK(core::ok(validateOpenGLShaderBindingMap(kPrimitivePbrOpenGLBindingMap)));
            CHECK(core::ok(validateShaderResourceLayout(kSkyboxShaderResourceLayout)));
            CHECK(core::ok(validateOpenGLShaderBindingMap(kSkyboxOpenGLBindingMap)));

            OpenGLSampledTextureBinding const *pbr_base_color = findOpenGLSampledTexture(
                kPrimitivePbrOpenGLBindingMap,
                "base_color_texture"
            );
            CHECK(pbr_base_color != nullptr);
            if (pbr_base_color != nullptr) {
                CHECK(pbr_base_color->texture_unit == kPrimitiveBaseColorTextureOpenGLSlot);
            }
            OpenGLSampledTextureBinding const *pbr_diffuse_irradiance = findOpenGLSampledTexture(
                kPrimitivePbrOpenGLBindingMap,
                "diffuse_irradiance_cubemap"
            );
            CHECK(pbr_diffuse_irradiance != nullptr);
            if (pbr_diffuse_irradiance != nullptr) {
                CHECK(pbr_diffuse_irradiance->texture_unit == kPrimitivePbrDiffuseIrradianceOpenGLSlot);
                CHECK(pbr_diffuse_irradiance->texture_unit != kPrimitiveBaseColorTextureOpenGLSlot);
            }
            OpenGLSampledTextureBinding const *pbr_metallic_roughness = findOpenGLSampledTexture(
                kPrimitivePbrOpenGLBindingMap,
                "metallic_roughness_texture"
            );
            CHECK(pbr_metallic_roughness != nullptr);
            if (pbr_metallic_roughness != nullptr) {
                CHECK(pbr_metallic_roughness->texture_unit == kPrimitivePbrMetallicRoughnessOpenGLSlot);
                CHECK(pbr_metallic_roughness->texture_unit != kPrimitiveBaseColorTextureOpenGLSlot);
                CHECK(pbr_metallic_roughness->texture_unit != kPrimitivePbrDiffuseIrradianceOpenGLSlot);
            }
            OpenGLSampledTextureBinding const *pbr_emissive = findOpenGLSampledTexture(
                kPrimitivePbrOpenGLBindingMap,
                "emissive_texture"
            );
            CHECK(pbr_emissive != nullptr);
            if (pbr_emissive != nullptr) {
                CHECK(pbr_emissive->texture_unit == kPrimitivePbrEmissiveOpenGLSlot);
                CHECK(pbr_emissive->texture_unit != kPrimitiveBaseColorTextureOpenGLSlot);
                CHECK(pbr_emissive->texture_unit != kPrimitivePbrDiffuseIrradianceOpenGLSlot);
                CHECK(pbr_emissive->texture_unit != kPrimitivePbrMetallicRoughnessOpenGLSlot);
            }
            OpenGLSampledTextureBinding const *pbr_occlusion = findOpenGLSampledTexture(
                kPrimitivePbrOpenGLBindingMap,
                "occlusion_texture"
            );
            CHECK(pbr_occlusion != nullptr);
            if (pbr_occlusion != nullptr) {
                CHECK(pbr_occlusion->texture_unit == kPrimitivePbrOcclusionOpenGLSlot);
                CHECK(pbr_occlusion->texture_unit != kPrimitiveBaseColorTextureOpenGLSlot);
                CHECK(pbr_occlusion->texture_unit != kPrimitivePbrDiffuseIrradianceOpenGLSlot);
                CHECK(pbr_occlusion->texture_unit != kPrimitivePbrMetallicRoughnessOpenGLSlot);
                CHECK(pbr_occlusion->texture_unit != kPrimitivePbrEmissiveOpenGLSlot);
            }
            OpenGLSampledTextureBinding const *pbr_normal = findOpenGLSampledTexture(
                kPrimitivePbrOpenGLBindingMap,
                "normal_texture"
            );
            CHECK(pbr_normal != nullptr);
            if (pbr_normal != nullptr) {
                CHECK(pbr_normal->texture_unit == kPrimitivePbrNormalOpenGLSlot);
                CHECK(pbr_normal->texture_unit != kPrimitiveBaseColorTextureOpenGLSlot);
                CHECK(pbr_normal->texture_unit != kPrimitivePbrDiffuseIrradianceOpenGLSlot);
                CHECK(pbr_normal->texture_unit != kPrimitivePbrMetallicRoughnessOpenGLSlot);
                CHECK(pbr_normal->texture_unit != kPrimitivePbrEmissiveOpenGLSlot);
                CHECK(pbr_normal->texture_unit != kPrimitivePbrOcclusionOpenGLSlot);
            }
            OpenGLSampledTextureBinding const *pbr_specular_prefiltered = findOpenGLSampledTexture(
                kPrimitivePbrOpenGLBindingMap,
                "specular_prefiltered_cubemap"
            );
            CHECK(pbr_specular_prefiltered != nullptr);
            if (pbr_specular_prefiltered != nullptr) {
                CHECK(pbr_specular_prefiltered->texture_unit == kPrimitivePbrSpecularPrefilteredOpenGLSlot);
                CHECK(pbr_specular_prefiltered->texture_unit != kPrimitiveBaseColorTextureOpenGLSlot);
                CHECK(pbr_specular_prefiltered->texture_unit != kPrimitivePbrDiffuseIrradianceOpenGLSlot);
                CHECK(pbr_specular_prefiltered->texture_unit != kPrimitivePbrMetallicRoughnessOpenGLSlot);
                CHECK(pbr_specular_prefiltered->texture_unit != kPrimitivePbrEmissiveOpenGLSlot);
                CHECK(pbr_specular_prefiltered->texture_unit != kPrimitivePbrOcclusionOpenGLSlot);
                CHECK(pbr_specular_prefiltered->texture_unit != kPrimitivePbrNormalOpenGLSlot);
            }
            OpenGLSampledTextureBinding const *pbr_specular_brdf = findOpenGLSampledTexture(
                kPrimitivePbrOpenGLBindingMap,
                "specular_brdf_lut"
            );
            CHECK(pbr_specular_brdf != nullptr);
            if (pbr_specular_brdf != nullptr) {
                CHECK(pbr_specular_brdf->texture_unit == kPrimitivePbrSpecularBrdfOpenGLSlot);
                CHECK(pbr_specular_brdf->texture_unit != kPrimitiveBaseColorTextureOpenGLSlot);
                CHECK(pbr_specular_brdf->texture_unit != kPrimitivePbrDiffuseIrradianceOpenGLSlot);
                CHECK(pbr_specular_brdf->texture_unit != kPrimitivePbrMetallicRoughnessOpenGLSlot);
                CHECK(pbr_specular_brdf->texture_unit != kPrimitivePbrEmissiveOpenGLSlot);
                CHECK(pbr_specular_brdf->texture_unit != kPrimitivePbrOcclusionOpenGLSlot);
                CHECK(pbr_specular_brdf->texture_unit != kPrimitivePbrNormalOpenGLSlot);
                CHECK(pbr_specular_brdf->texture_unit != kPrimitivePbrSpecularPrefilteredOpenGLSlot);
            }

            ShaderResourceLayout duplicate_resource_layout{
                .name      = "duplicate-resource",
                .resources = {
                              {
                        .name                  = "A",
                        .type                  = ShaderResourceType::UniformBuffer,
                        .stages                = ShaderStageMask::None,
                        .sampled_texture_model = SampledTextureModel::Combined,
                        .paired_sampler_name   = {},
                    },
                              {
                        .name                  = "A",
                        .type                  = ShaderResourceType::CombinedTextureSampler,
                        .stages                = ShaderStageMask::None,
                        .sampled_texture_model = SampledTextureModel::Combined,
                        .paired_sampler_name   = {},
                    },
                              },
            };
            CHECK_FALSE(core::ok(validateShaderResourceLayout(duplicate_resource_layout)));

            ShaderResourceLayout missing_sampler_layout{
                .name      = "missing-sampler",
                .resources = {
                              {
                        .name                  = "base_color_texture",
                        .type                  = ShaderResourceType::Texture2D,
                        .stages                = ShaderStageMask::None,
                        .sampled_texture_model = SampledTextureModel::Separate,
                        .paired_sampler_name   = {},
                    },
                              },
            };
            CHECK_FALSE(core::ok(validateShaderResourceLayout(missing_sampler_layout)));

            OpenGLShaderBindingMap duplicate_opengl_map{
                .name           = "duplicate-opengl-slot",
                .uniform_blocks = {
                                   {
                                   .resource_name = "A",
                                   .glsl_name     = "A",
                                   .binding_slot  = 0,
                                   },
                                   {
                                   .resource_name = "B",
                                   .glsl_name     = "B",
                                   .binding_slot  = 0,
                                   },
                                   },
                .sampled_textures = {  },
            };
            CHECK_FALSE(core::ok(validateOpenGLShaderBindingMap(duplicate_opengl_map)));
        }

        TEST_CASE("GLSL compiler reports missing source file") {
            std::filesystem::path const root = testRoot();
            std::filesystem::remove_all(root);
            std::filesystem::create_directories(root);

            GlslCompileDesc const desc{
                .source_path      = root / "missing.frag.glsl",
                .stage            = ShaderStage::Fragment,
                .output_directory = root / "cache",
                .executable_path  = {},
            };
            GlslCompileResult const result = compileGlsl(desc);

            CHECK_FALSE(core::ok(result));
            if (!core::ok(result)) {
                CHECK(result.error().code == core::ErrorCode::FileNotFound);
                CHECK(result.error().message.find("GLSL source file does not exist") != std::string::npos);
            }

            std::filesystem::remove_all(root);
        }

        TEST_CASE("GLSL compiler reports missing explicit glslc executable") {
            std::filesystem::path const root = testRoot() / "missing_glslc";
            std::filesystem::remove_all(root);
            std::filesystem::create_directories(root);

            std::filesystem::path const source_path = root / "valid.frag.glsl";
            {
                std::ofstream output{source_path, std::ios::out | std::ios::binary};
                output << "#version 450 core\nlayout(location = 0) out vec4 out_color;\n"
                          "void main() { out_color = vec4(1.0); }\n";
            }

            GlslCompileResult const result = compileGlsl(
                {
                    .source_path      = source_path,
                    .stage            = ShaderStage::Fragment,
                    .output_directory = root / "cache",
                    .executable_path  = root / "missing" / "glslc",
                }
            );

            CHECK_FALSE(core::ok(result));
            if (!core::ok(result)) {
                CHECK(result.error().code == core::ErrorCode::FileNotFound);
                CHECK(result.error().message.find("glslc executable does not exist") != std::string::npos);
            }

            std::filesystem::remove_all(root);
        }

        TEST_CASE("GLSL compiler validates primitive GLSL shaders with glslc") {
            std::filesystem::path const root = testRoot() / "primitive_compile";
            std::filesystem::remove_all(root);

            std::filesystem::path const vertex_source_path   = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} /
                                                               "shaders" / "primitive.vert.glsl";
            std::filesystem::path const fragment_source_path = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} /
                                                               "shaders" / "primitive.frag.glsl";
            GlslCompileResult const     vertex_result        = compileGlsl(
                {
                    .source_path        = vertex_source_path,
                    .stage              = ShaderStage::Vertex,
                    .output_directory   = root,
                    .executable_path    = {},
                    .resource_layout    = &kPrimitiveShaderResourceLayout,
                    .opengl_binding_map = &kPrimitiveOpenGLBindingMap,
                }
            );
            GlslCompileResult const fragment_result = compileGlsl(
                {
                    .source_path        = fragment_source_path,
                    .stage              = ShaderStage::Fragment,
                    .output_directory   = root,
                    .executable_path    = {},
                    .resource_layout    = &kPrimitiveShaderResourceLayout,
                    .opengl_binding_map = &kPrimitiveOpenGLBindingMap,
                }
            );

            if (!core::ok(vertex_result) || !core::ok(fragment_result)) {
                bool const compiler_missing =
                    (!core::ok(vertex_result) && vertex_result.error().code == core::ErrorCode::IoError) ||
                    (!core::ok(fragment_result) && fragment_result.error().code == core::ErrorCode::IoError);
                if (compiler_missing) {
                    MESSAGE("Skipping primitive GLSL compile test because glslc is not runnable in this environment.");
                    std::filesystem::remove_all(root);
                    return;
                }
            }

            CHECK(core::ok(vertex_result));
            CHECK(core::ok(fragment_result));
            if (!core::ok(vertex_result) || !core::ok(fragment_result)) {
                if (!core::ok(vertex_result)) {
                    MESSAGE(vertex_result.error().message);
                }
                if (!core::ok(fragment_result)) {
                    MESSAGE(fragment_result.error().message);
                }
                std::filesystem::remove_all(root);
                return;
            }

            CHECK(vertex_result->glsl_source.find("#version 450") != std::string::npos);
            CHECK(vertex_result->glsl_source.find("uniform ViewUniformBlock") != std::string::npos);
            CHECK(vertex_result->glsl_source.find("uniform PrimitiveUniformBlock") != std::string::npos);
            CHECK(
                vertex_result->glsl_source.find("view_projection * local_to_world * vec4(in_position, 1.0)") !=
                std::string::npos
            );
            CHECK(std::filesystem::exists(vertex_result->output_path));
            CHECK(std::filesystem::exists(vertex_result->output_path.parent_path() / "primitive_vert.vertex.spv.log"));

            CHECK(fragment_result->glsl_source.find("#version 450") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("uniform sampler2D base_color_texture") != std::string::npos);
            CHECK(std::filesystem::exists(fragment_result->output_path));
            CHECK(
                std::filesystem::exists(fragment_result->output_path.parent_path() / "primitive_frag.fragment.spv.log")
            );

            OpenGLUniformBlockBinding const *primitive_uniform = findOpenGLUniformBlock(
                fragment_result->opengl_binding_map,
                "PrimitiveUniformBlock"
            );
            CHECK(primitive_uniform != nullptr);
            if (primitive_uniform != nullptr) {
                CHECK(primitive_uniform->binding_slot == 1U);
                CHECK(primitive_uniform->glsl_name == "PrimitiveUniformBlock");
            }

            OpenGLSampledTextureBinding const *base_color_texture = findOpenGLSampledTexture(
                fragment_result->opengl_binding_map,
                "base_color_texture"
            );
            CHECK(base_color_texture != nullptr);
            if (base_color_texture != nullptr) {
                CHECK(base_color_texture->texture_unit == 0U);
                CHECK(base_color_texture->glsl_name == "base_color_texture");
            }

            std::filesystem::remove_all(root);
        }

        TEST_CASE("GLSL compiler validates flat lit static mesh shaders with glslc") {
            std::filesystem::path const root = testRoot() / "static_mesh_flat_compile";
            std::filesystem::remove_all(root);

            std::filesystem::path const vertex_source_path   = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} /
                                                               "shaders" / "static_mesh_flat.vert.glsl";
            std::filesystem::path const fragment_source_path = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} /
                                                               "shaders" / "static_mesh_flat.frag.glsl";
            GlslCompileResult const     vertex_result        = compileGlsl(
                {
                    .source_path        = vertex_source_path,
                    .stage              = ShaderStage::Vertex,
                    .output_directory   = root,
                    .executable_path    = {},
                    .resource_layout    = &kPrimitivePbrShaderResourceLayout,
                    .opengl_binding_map = &kPrimitivePbrOpenGLBindingMap,
                }
            );
            GlslCompileResult const fragment_result = compileGlsl(
                {
                    .source_path        = fragment_source_path,
                    .stage              = ShaderStage::Fragment,
                    .output_directory   = root,
                    .executable_path    = {},
                    .resource_layout    = &kPrimitivePbrShaderResourceLayout,
                    .opengl_binding_map = &kPrimitivePbrOpenGLBindingMap,
                }
            );

            if (!core::ok(vertex_result) || !core::ok(fragment_result)) {
                bool const compiler_missing =
                    (!core::ok(vertex_result) && vertex_result.error().code == core::ErrorCode::IoError) ||
                    (!core::ok(fragment_result) && fragment_result.error().code == core::ErrorCode::IoError);
                if (compiler_missing) {
                    MESSAGE("Skipping flat lit GLSL compile test because glslc is not runnable in this environment.");
                    std::filesystem::remove_all(root);
                    return;
                }
            }

            CHECK(core::ok(vertex_result));
            CHECK(core::ok(fragment_result));
            if (!core::ok(vertex_result) || !core::ok(fragment_result)) {
                if (!core::ok(vertex_result)) {
                    MESSAGE(vertex_result.error().message);
                }
                if (!core::ok(fragment_result)) {
                    MESSAGE(fragment_result.error().message);
                }
                std::filesystem::remove_all(root);
                return;
            }

            CHECK(vertex_result->glsl_source.find("out vec3 world_normal") != std::string::npos);
            CHECK(vertex_result->glsl_source.find("in_normal") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("light_direction") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("light_color_intensity") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("lambert") != std::string::npos);
            CHECK(std::filesystem::exists(vertex_result->output_path));
            CHECK(std::filesystem::exists(fragment_result->output_path));

            std::filesystem::remove_all(root);
        }

        TEST_CASE("GLSL compiler validates PBR static mesh shaders with glslc") {
            std::filesystem::path const root = testRoot() / "static_mesh_pbr_compile";
            std::filesystem::remove_all(root);

            std::filesystem::path const vertex_source_path   = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} /
                                                               "shaders" / "static_mesh_pbr.vert.glsl";
            std::filesystem::path const fragment_source_path = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} /
                                                               "shaders" / "static_mesh_pbr.frag.glsl";
            GlslCompileResult const     vertex_result        = compileGlsl(
                {
                    .source_path        = vertex_source_path,
                    .stage              = ShaderStage::Vertex,
                    .output_directory   = root,
                    .executable_path    = {},
                    .resource_layout    = &kPrimitivePbrShaderResourceLayout,
                    .opengl_binding_map = &kPrimitivePbrOpenGLBindingMap,
                }
            );
            GlslCompileResult const fragment_result = compileGlsl(
                {
                    .source_path        = fragment_source_path,
                    .stage              = ShaderStage::Fragment,
                    .output_directory   = root,
                    .executable_path    = {},
                    .resource_layout    = &kPrimitivePbrShaderResourceLayout,
                    .opengl_binding_map = &kPrimitivePbrOpenGLBindingMap,
                }
            );

            if (!core::ok(vertex_result) || !core::ok(fragment_result)) {
                bool const compiler_missing =
                    (!core::ok(vertex_result) && vertex_result.error().code == core::ErrorCode::IoError) ||
                    (!core::ok(fragment_result) && fragment_result.error().code == core::ErrorCode::IoError);
                if (compiler_missing) {
                    MESSAGE("Skipping PBR GLSL compile test because glslc is not runnable in this environment.");
                    std::filesystem::remove_all(root);
                    return;
                }
            }

            CHECK(core::ok(vertex_result));
            CHECK(core::ok(fragment_result));
            if (!core::ok(vertex_result) || !core::ok(fragment_result)) {
                if (!core::ok(vertex_result)) {
                    MESSAGE(vertex_result.error().message);
                }
                if (!core::ok(fragment_result)) {
                    MESSAGE(fragment_result.error().message);
                }
                std::filesystem::remove_all(root);
                return;
            }

            CHECK(vertex_result->glsl_source.find("world_normal") != std::string::npos);
            CHECK(vertex_result->glsl_source.find("in_tangent") != std::string::npos);
            CHECK(vertex_result->glsl_source.find("world_tangent") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("EnvironmentUniformBlock") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("pbr_debug") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("PBR_DEBUG_SPECULAR_IBL") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("writePbrDebugColor") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("uniform samplerCube diffuse_irradiance_cubemap") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("uniform sampler2D metallic_roughness_texture") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("uniform sampler2D emissive_texture") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("uniform sampler2D occlusion_texture") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("uniform sampler2D normal_texture") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("uniform samplerCube specular_prefiltered_cubemap") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("uniform sampler2D specular_brdf_lut") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("ibl_specular_lod") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("worldToIblDirection") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("safeNormalize(direction, vec3(0.0, 1.0, 0.0))") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("vec3(direction.x, direction.z, -direction.y)") == std::string::npos);
            CHECK(fragment_result->glsl_source.find("vec3(direction.z, direction.y, direction.x)") == std::string::npos);
            CHECK(fragment_result->glsl_source.find("texture(diffuse_irradiance_cubemap, ibl_normal)") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("texture(diffuse_irradiance_cubemap, normal)") == std::string::npos);
            CHECK(fragment_result->glsl_source.find("roughness, 0.0, 1.0") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("reflection_dir") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("reflect(-view_dir, normal)") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("worldToIblDirection(reflection_dir)") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("worldToIblDirection(-reflection_dir)") == std::string::npos);
            CHECK(fragment_result->glsl_source.find("mat3(view) * reflect") == std::string::npos);
            CHECK(fragment_result->glsl_source.find("textureLod(specular_prefiltered_cubemap, ibl_reflection_dir, specular_lod)") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("texture(specular_brdf_lut") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("direct_specular") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("prefiltered_specular") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("prefiltered_specular_f0") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("specular_weight") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("vec3(specular_brdf, 0.0)") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("texture(metallic_roughness_texture, tex_coord)") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("texture(emissive_texture, tex_coord)") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("texture(occlusion_texture, tex_coord).r") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("texture(normal_texture, tex_coord)") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("environmentColor") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("distributionGGX") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("camera_position.xyz - world_position") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("material_metallic_factor") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("material_roughness_factor") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("material_emissive_factor") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("material_occlusion_strength") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("material_normal_scale") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("mat3(tangent, bitangent, normal)") != std::string::npos);
            CHECK(std::filesystem::exists(vertex_result->output_path));
            CHECK(std::filesystem::exists(fragment_result->output_path));

            std::filesystem::remove_all(root);
        }

        TEST_CASE("GLSL compiler validates reference03 PBR diagnostic fragment shader with glslc") {
            std::filesystem::path const root = testRoot() / "static_mesh_pbr_reference03_compile";
            std::filesystem::remove_all(root);

            std::filesystem::path const fragment_source_path = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} /
                                                               "shaders" / "static_mesh_pbr_reference03.frag.glsl";
            GlslCompileResult const     fragment_result      = compileGlsl(
                {
                    .source_path        = fragment_source_path,
                    .stage              = ShaderStage::Fragment,
                    .output_directory   = root,
                    .executable_path    = {},
                    .resource_layout    = &kPrimitivePbrShaderResourceLayout,
                    .opengl_binding_map = &kPrimitivePbrOpenGLBindingMap,
                }
            );

            if (!core::ok(fragment_result) && fragment_result.error().code == core::ErrorCode::IoError) {
                MESSAGE("Skipping reference03 PBR GLSL compile test because glslc is not runnable in this environment.");
                std::filesystem::remove_all(root);
                return;
            }

            CHECK(core::ok(fragment_result));
            if (!core::ok(fragment_result)) {
                MESSAGE(fragment_result.error().message);
                std::filesystem::remove_all(root);
                return;
            }

            CHECK(fragment_result->glsl_source.find("EnvironmentUniformBlock") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("fresnelSchlickRoughness") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("position_dx * uv_dy.t - position_dy * uv_dx.t") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("vec3 kS = fresnel") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic)") != std::string::npos);
            CHECK(
                fragment_result->glsl_source.find(
                    "textureLod(specular_prefiltered_cubemap, ibl_reflection_dir, specular_lod)"
                ) != std::string::npos
            );
            CHECK(
                fragment_result->glsl_source.find(
                    "vec3 specular_weight = fresnel_ambient * specular_brdf.x + specular_brdf.y"
                ) != std::string::npos
            );
            CHECK(fragment_result->glsl_source.find("writePbrDebugColor") != std::string::npos);
            CHECK(fragment_result->glsl_source.find("reinhardToneMap") == std::string::npos);
            CHECK(fragment_result->glsl_source.find("linearToSrgb") == std::string::npos);
            CHECK(std::filesystem::exists(fragment_result->output_path));

            std::filesystem::remove_all(root);
        }

        TEST_CASE("GLSL compiler validates IBL compute shaders with glslc") {
            std::filesystem::path const root = testRoot() / "ibl_compute_compile";
            std::filesystem::remove_all(root);

            std::filesystem::path const diffuse_source_path  = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} /
                                                               "shaders" / "ibl_diffuse_irradiance.comp.glsl";
            std::filesystem::path const specular_source_path = std::filesystem::path{DELTA_GRFX_CONTENT_DIR} /
                                                               "shaders" / "ibl_specular_prefilter.comp.glsl";
            GlslCompileResult const     diffuse_result       = compileGlsl(
                {
                    .source_path        = diffuse_source_path,
                    .stage              = ShaderStage::Compute,
                    .output_directory   = root,
                    .executable_path    = {},
                    .resource_layout    = nullptr,
                    .opengl_binding_map = nullptr,
                }
            );
            GlslCompileResult const specular_result = compileGlsl(
                {
                    .source_path        = specular_source_path,
                    .stage              = ShaderStage::Compute,
                    .output_directory   = root,
                    .executable_path    = {},
                    .resource_layout    = nullptr,
                    .opengl_binding_map = nullptr,
                }
            );

            if (!core::ok(diffuse_result) || !core::ok(specular_result)) {
                bool const compiler_missing =
                    (!core::ok(diffuse_result) && diffuse_result.error().code == core::ErrorCode::IoError) ||
                    (!core::ok(specular_result) && specular_result.error().code == core::ErrorCode::IoError);
                if (compiler_missing) {
                    MESSAGE("Skipping IBL compute GLSL compile test because glslc is not runnable in this environment.");
                    std::filesystem::remove_all(root);
                    return;
                }
            }

            CHECK(core::ok(diffuse_result));
            CHECK(core::ok(specular_result));
            if (!core::ok(diffuse_result) || !core::ok(specular_result)) {
                if (!core::ok(diffuse_result)) {
                    MESSAGE(diffuse_result.error().message);
                }
                if (!core::ok(specular_result)) {
                    MESSAGE(specular_result.error().message);
                }
                std::filesystem::remove_all(root);
                return;
            }

            CHECK(diffuse_result->glsl_source.find("layout(local_size_x = 8") != std::string::npos);
            CHECK(diffuse_result->glsl_source.find("imageCube u_diffuse_irradiance_cubemap") != std::string::npos);
            CHECK(diffuse_result->glsl_source.find("sum / PI") != std::string::npos);
            CHECK(specular_result->glsl_source.find("imageCube u_specular_prefiltered_cubemap") != std::string::npos);
            CHECK(specular_result->glsl_source.find("roughness = u_mip_count > 1") != std::string::npos);
            CHECK(std::filesystem::exists(diffuse_result->output_path));
            CHECK(std::filesystem::exists(specular_result->output_path));

            std::filesystem::remove_all(root);
        }

    } // namespace
} // namespace delta::grfx::shader
