#include "render/draw/static_mesh_draw.hpp"

#include "asset/builtin/catalog.hpp"
#include "asset/material/material_asset.hpp"
#include "core/types.hpp"
#include "math/vector.hpp"
#include "render/cache/static_mesh_gpu_cache.hpp"
#include "render/cache/static_mesh_texture_cache.hpp"
#include "render/item/light_item.hpp"
#include "render/item/static_mesh_item.hpp"
#include "render/material/static_mesh_material_resolver.hpp"
#include "render/pipeline/static_mesh_primitive_pipeline.hpp"
#include "render/resource/material.hpp"
#include "render/view/environment_uniform.hpp"
#include "render/view/render_view.hpp"
#include "render/view/view_uniform.hpp"
#include "rhi/resource_set.hpp"
#include "rhi/texture.hpp"

#include <algorithm>
#include <array>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace delta::grfx::render {
    namespace {

        inline constexpr char const *kViewUniformResource              = "ViewUniformBlock";
        inline constexpr char const *kPrimitiveUniformResource         = "PrimitiveUniformBlock";
        inline constexpr char const *kEnvironmentUniformResource       = "EnvironmentUniformBlock";
        inline constexpr char const *kBaseColorTextureResource         = "base_color_texture";
        inline constexpr char const *kDiffuseIrradianceResource        = "diffuse_irradiance_cubemap";
        inline constexpr char const *kSpecularPrefilteredResource      = "specular_prefiltered_cubemap";
        inline constexpr char const *kSpecularBrdfResource             = "specular_brdf_lut";
        inline constexpr char const *kMetallicRoughnessTextureResource = "metallic_roughness_texture";
        inline constexpr char const *kEmissiveTextureResource          = "emissive_texture";
        inline constexpr char const *kOcclusionTextureResource         = "occlusion_texture";
        inline constexpr char const *kNormalTextureResource            = "normal_texture";

        struct alignas(16) PrimitiveUniform {
            math::Mat4x4 local_to_world;
            math::Vec4   material_base_color;
            int          material_has_base_color_texture         = 0;
            float        material_metallic_factor                = 1.0F;
            float        material_roughness_factor               = 1.0F;
            int          material_has_metallic_roughness_texture = 0;
            int          material_has_emissive_texture           = 0;
            int          material_has_occlusion_texture          = 0;
            int          material_has_normal_texture             = 0;
            float        material_occlusion_strength             = 1.0F;
            float        material_normal_scale                   = 1.0F;
            float        material_padding0                       = 0.0F;
            float        material_padding1                       = 0.0F;
            float        material_padding2                       = 0.0F;
            math::Vec4   material_emissive_factor;
            math::Vec4   light_direction;
            math::Vec4   light_color_intensity;
            math::Vec4   ambient_color_intensity;
        };

        [[nodiscard]] math::Vec4 lightDirectionUniform(std::span<DirectionalLightItem const> directional_lights) noexcept {
            if (directional_lights.empty()) {
                return {0.0F, 0.0F, -1.0F, 0.0F};
            }
            math::Vec3 const direction = directional_lights.front().direction;
            return {direction.x, direction.y, direction.z, 0.0F};
        }

        [[nodiscard]] math::Vec4 lightColorIntensityUniform(std::span<DirectionalLightItem const> directional_lights) noexcept {
            if (directional_lights.empty()) {
                return {1.0F, 1.0F, 1.0F, 0.0F};
            }
            DirectionalLightItem const &light = directional_lights.front();
            return {light.color.x, light.color.y, light.color.z, light.intensity};
        }

        void applyPointLightsUniform(
            std::span<PointLightItem const> point_lights,
            EnvironmentUniform             &environment_uniform
        ) noexcept {
            core::usize const light_count         = std::min(point_lights.size(), kMaxPbrPointLights);
            environment_uniform.point_light_count = {static_cast<core::f32>(light_count), 0.0F, 0.0F, 0.0F};
            for (core::usize index = 0; index < light_count; ++index) {
                PointLightItem const &light                      = point_lights[index];
                environment_uniform.point_light_positions[index] = {
                    light.position.x,
                    light.position.y,
                    light.position.z,
                    light.range,
                };
                environment_uniform.point_light_colors_intensities[index] = {
                    light.color.x,
                    light.color.y,
                    light.color.z,
                    light.intensity,
                };
            }
        }

        [[nodiscard]] bool primitivePipelineOptionsEqual(
            RenderDebugOptions const &lhs,
            RenderDebugOptions const &rhs
        ) {
            return lhs.static_mesh_shader == rhs.static_mesh_shader &&
                   lhs.static_mesh_vertex_shader == rhs.static_mesh_vertex_shader &&
                   lhs.static_mesh_fragment_shader == rhs.static_mesh_fragment_shader &&
                   lhs.static_mesh_raster == rhs.static_mesh_raster;
        }

    } // namespace

    StaticMeshDraw::~StaticMeshDraw() {
        shutdown();
    }

    core::Status StaticMeshDraw::initialize(
        asset::AssetServer const &asset_server,
        shader::ShaderToolchain   shader_toolchain,
        RenderDebugOptions        debug_options
    ) {
        debug_options_ = debug_options;

        if (primitive_pipeline_.isValid() && view_uniform_buffer_.isValid() &&
            environment_uniform_buffer_.isValid() &&
            primitive_uniform_buffer_.isValid()) {
            return {};
        }

        core::Status primitive_pipeline_status = primitive_pipeline_.initialize(
            asset_server,
            shader_toolchain,
            debug_options
        );
        if (!core::ok(primitive_pipeline_status)) {
            shutdown();
            return core::fail(primitive_pipeline_status.error());
        }

        core::Status view_uniform_status = view_uniform_buffer_.create({.size_bytes = sizeof(ViewUniform)});
        if (!core::ok(view_uniform_status)) {
            shutdown();
            return core::fail(
                view_uniform_status.error().code,
                "Failed to create static mesh draw view uniform buffer: " + view_uniform_status.error().message
            );
        }

        core::Status environment_uniform_status =
            environment_uniform_buffer_.create({.size_bytes = sizeof(EnvironmentUniform)});
        if (!core::ok(environment_uniform_status)) {
            shutdown();
            return core::fail(
                environment_uniform_status.error().code,
                "Failed to create static mesh draw environment uniform buffer: " +
                    environment_uniform_status.error().message
            );
        }

        core::Status primitive_uniform_status = primitive_uniform_buffer_.create(
            {.size_bytes = sizeof(PrimitiveUniform)}
        );
        if (!core::ok(primitive_uniform_status)) {
            shutdown();
            return core::fail(
                primitive_uniform_status.error().code,
                "Failed to create static mesh draw primitive uniform buffer: " +
                    primitive_uniform_status.error().message
            );
        }

        return {};
    }

    void StaticMeshDraw::shutdown() {
        primitive_uniform_buffer_.destroy();
        environment_uniform_buffer_.destroy();
        view_uniform_buffer_.destroy();
        primitive_pipeline_.shutdown();
        debug_options_ = {};
    }

    core::Status StaticMeshDraw::setDebugOptions(RenderDebugOptions options) {
        if (!primitivePipelineOptionsEqual(debug_options_, options)) {
            core::Status const pipeline_status = primitive_pipeline_.setDebugOptions(options);
            if (!core::ok(pipeline_status)) {
                return core::fail(pipeline_status.error());
            }
        }

        debug_options_ = std::move(options);
        return {};
    }

    void StaticMeshDraw::draw(
        RenderView const                     &view,
        std::span<StaticMeshRenderItem const> render_items,
        std::span<DirectionalLightItem const> directional_lights,
        std::span<PointLightItem const>       point_lights,
        RenderEnvironment const              &environment,
        PreparedIblEnvironment const         &prepared_ibl,
        StaticMeshDrawResources               resources
    ) {
        primitive_pipeline_.reloadIfNeeded();

        if (!resources.isValid() || !primitive_pipeline_.isValid() || !view_uniform_buffer_.isValid() ||
            !environment_uniform_buffer_.isValid() || !primitive_uniform_buffer_.isValid()) {
            return;
        }
        bool const uses_pbr = usesPbrStaticMeshResources(debug_options_.static_mesh_shader);
        if (uses_pbr && (prepared_ibl.diffuse_irradiance_cubemap == nullptr ||
                         prepared_ibl.specular_prefiltered_cubemap == nullptr ||
                         prepared_ibl.specular_brdf_lut == nullptr)) {
            return;
        }

        ViewUniform const view_uniform = viewUniformFrom(view);
        if (!view_uniform_buffer_.update(&view_uniform, sizeof(view_uniform))) {
            return;
        }
        EnvironmentUniform environment_uniform = environmentUniformFrom(environment);
        environment_uniform.ibl_specular_lod.x = prepared_ibl.specular_mip_count > 0U
                                                   ? static_cast<core::f32>(prepared_ibl.specular_mip_count - 1U)
                                                   : 0.0F;
        environment_uniform.pbr_debug.x        = static_cast<core::f32>(debug_options_.pbr_debug_mode);
        applyPointLightsUniform(point_lights, environment_uniform);
        if (!environment_uniform_buffer_.update(&environment_uniform, sizeof(environment_uniform))) {
            return;
        }

        primitive_pipeline_.bind();
        std::array<rhi::UniformBufferBinding, 3> const frame_uniform_bindings{
            rhi::UniformBufferBinding{
                                      .resource_name = kViewUniformResource,
                                      .buffer        = &view_uniform_buffer_,
                                      },
            rhi::UniformBufferBinding{
                                      .resource_name = kEnvironmentUniformResource,
                                      .buffer        = &environment_uniform_buffer_,
                                      },
            rhi::UniformBufferBinding{
                                      .resource_name = kPrimitiveUniformResource,
                                      .buffer        = &primitive_uniform_buffer_,
                                      },
        };
        std::array<rhi::TextureCubeBinding, 2> frame_texture_cube_bindings{};
        core::usize                            frame_texture_cube_binding_count = 0;
        if (prepared_ibl.diffuse_irradiance_cubemap != nullptr) {
            frame_texture_cube_bindings[frame_texture_cube_binding_count++] = rhi::TextureCubeBinding{
                .resource_name = kDiffuseIrradianceResource,
                .texture       = prepared_ibl.diffuse_irradiance_cubemap,
                .texture_view  = nullptr,
            };
        }
        if (prepared_ibl.specular_prefiltered_cubemap != nullptr) {
            frame_texture_cube_bindings[frame_texture_cube_binding_count++] = rhi::TextureCubeBinding{
                .resource_name = kSpecularPrefilteredResource,
                .texture       = prepared_ibl.specular_prefiltered_cubemap,
                .texture_view  = nullptr,
            };
        }

        std::array<rhi::Texture2DBinding, 1> frame_texture_2d_bindings{};
        core::usize                          frame_texture_2d_binding_count = 0;
        if (prepared_ibl.specular_brdf_lut != nullptr) {
            frame_texture_2d_bindings[frame_texture_2d_binding_count++] = rhi::Texture2DBinding{
                .resource_name = kSpecularBrdfResource,
                .texture       = prepared_ibl.specular_brdf_lut,
                .texture_view  = nullptr,
            };
        }

        rhi::ResourceSet const frame_resource_set{
            {
             .uniform_buffers = frame_uniform_bindings,
             .textures_2d     = std::span{frame_texture_2d_bindings.data(), frame_texture_2d_binding_count},
             .texture_cubes   = std::span{frame_texture_cube_bindings.data(), frame_texture_cube_binding_count},
             }
        };
        if (!core::ok(primitive_pipeline_.bindResourceSet(frame_resource_set))) {
            primitive_pipeline_.unbind();
            return;
        }

        math::Vec4 const light_direction         = lightDirectionUniform(directional_lights);
        math::Vec4 const light_color_intensity   = lightColorIntensityUniform(directional_lights);
        math::Vec4 const ambient_color_intensity = {0.12F, 0.12F, 0.12F, 1.0F};
        for (StaticMeshRenderItem const &item: render_items) {
            StaticMeshGpuCacheEntry *mesh = resources.mesh_cache->resolve(item);
            if (mesh == nullptr || !mesh->mesh.isValid()) {
                continue;
            }

            for (asset::mesh::StaticMeshPrimitive const &primitive: mesh->primitives) {
                MaterialDesc const material = resolveMaterialForSlot(
                    item,
                    *mesh,
                    primitive.material_slot_index,
                    *resources.material_resolver
                );
                rhi::Texture2D const *base_texture = resources.texture_cache->resolveBaseColorTexture(material);
                rhi::Texture2D const *metallic_roughness_texture =
                    resources.texture_cache->resolveMetallicRoughnessTexture(material);
                rhi::Texture2D const  *normal_texture    = resources.texture_cache->resolveNormalTexture(material);
                rhi::Texture2D const  *occlusion_texture = resources.texture_cache->resolveOcclusionTexture(material);
                rhi::Texture2D const  *emissive_texture  = resources.texture_cache->resolveEmissiveTexture(material);
                PrimitiveUniform const primitive_uniform{
                    .local_to_world                          = item.local_to_world,
                    .material_base_color                     = material.base_color,
                    .material_has_base_color_texture         = base_texture != nullptr ? 1 : 0,
                    .material_metallic_factor                = material.metallic_factor,
                    .material_roughness_factor               = material.roughness_factor,
                    .material_has_metallic_roughness_texture = metallic_roughness_texture != nullptr ? 1 : 0,
                    .material_has_emissive_texture           = emissive_texture != nullptr ? 1 : 0,
                    .material_has_occlusion_texture          = occlusion_texture != nullptr ? 1 : 0,
                    .material_has_normal_texture             = normal_texture != nullptr ? 1 : 0,
                    .material_occlusion_strength             = material.occlusion_strength,
                    .material_normal_scale                   = material.normal_scale,
                    .material_padding0                       = 0.0F,
                    .material_padding1                       = 0.0F,
                    .material_padding2                       = 0.0F,
                    .material_emissive_factor                = {
                                                                material.emissive_factor.x,
                                                                material.emissive_factor.y,
                                                                material.emissive_factor.z,
                                                                0.0F,
                                                                },
                    .light_direction         = light_direction,
                    .light_color_intensity   = light_color_intensity,
                    .ambient_color_intensity = ambient_color_intensity,
                };
                if (!primitive_uniform_buffer_.update(&primitive_uniform, sizeof(primitive_uniform))) {
                    continue;
                }
                if (base_texture != nullptr || metallic_roughness_texture != nullptr || emissive_texture != nullptr ||
                    occlusion_texture != nullptr || normal_texture != nullptr) {
                    std::array<rhi::Texture2DBinding, 5> texture_bindings{};
                    core::usize                          texture_binding_count = 0;
                    if (base_texture != nullptr) {
                        texture_bindings[texture_binding_count++] = rhi::Texture2DBinding{
                            .resource_name = kBaseColorTextureResource,
                            .texture       = base_texture,
                        };
                    }
                    if (metallic_roughness_texture != nullptr) {
                        texture_bindings[texture_binding_count++] = rhi::Texture2DBinding{
                            .resource_name = kMetallicRoughnessTextureResource,
                            .texture       = metallic_roughness_texture,
                        };
                    }
                    if (emissive_texture != nullptr) {
                        texture_bindings[texture_binding_count++] = rhi::Texture2DBinding{
                            .resource_name = kEmissiveTextureResource,
                            .texture       = emissive_texture,
                        };
                    }
                    if (occlusion_texture != nullptr) {
                        texture_bindings[texture_binding_count++] = rhi::Texture2DBinding{
                            .resource_name = kOcclusionTextureResource,
                            .texture       = occlusion_texture,
                        };
                    }
                    if (normal_texture != nullptr) {
                        texture_bindings[texture_binding_count++] = rhi::Texture2DBinding{
                            .resource_name = kNormalTextureResource,
                            .texture       = normal_texture,
                        };
                    }
                    rhi::ResourceSet const material_resource_set{
                        {
                         .uniform_buffers = {},
                         .textures_2d     = std::span{texture_bindings.data(), texture_binding_count},
                         .texture_cubes   = {},
                         }
                    };
                    if (!core::ok(primitive_pipeline_.bindResourceSet(material_resource_set))) {
                        continue;
                    }
                }
                mesh->mesh.drawIndexedRange(primitive.index_start, primitive.index_count);
            }
        }
        primitive_pipeline_.unbind();
    }

    MaterialDesc StaticMeshDraw::resolveMaterialForSlot(
        StaticMeshRenderItem const    &item,
        StaticMeshGpuCacheEntry const &mesh,
        core::usize                    material_slot_index,
        StaticMeshMaterialResolver    &material_resolver
    ) {
        for (scene::StaticMeshMaterialOverride const &override_material: item.material_overrides) {
            if (override_material.slot_index == material_slot_index) {
                return material_resolver.resolve(override_material.material);
            }
        }

        if (material_slot_index == 0U && item.material.canonical_uri != asset::builtin::kDefaultMaterialUri) {
            return material_resolver.resolve(item.material);
        }

        if (material_slot_index < mesh.material_slots.size()) {
            return materialDescFrom(mesh.material_slots[material_slot_index].default_material);
        }

        return materialDescFrom(asset::material::makeBuiltinMaterialAsset(asset::material::BuiltinMaterialAssetKind::Default));
    }

} // namespace delta::grfx::render
