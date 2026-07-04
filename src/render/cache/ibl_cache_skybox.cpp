#include "asset/texture/hdr_texture_loader.hpp"
#include "asset/texture/texture_asset.hpp"
#include "asset/texture/texture_loader.hpp"
#include "core/logger.hpp"
#include "render/cache/ibl_cache_internal.hpp"
#include "render/ibl/diffuse_irradiance_bake.hpp"
#include "render/ibl/equirectangular_cubemap.hpp"
#include "render/ibl/ibl_dirty_policy.hpp"
#include "rhi/texture_transform.hpp"

#include <array>
#include <chrono>
#include <string>
#include <utility>

namespace delta::grfx::render {
    namespace {

        inline constexpr core::u32 kDefaultHdrBackgroundCubemapSize = 512;

        [[nodiscard]] core::f32 elapsedMilliseconds(std::chrono::steady_clock::time_point start) noexcept {
            return std::chrono::duration<core::f32, std::milli>(std::chrono::steady_clock::now() - start).count();
        }

    } // namespace

    bool prepareSkyboxCubemaps(
        IblCacheState          &state,
        SkyboxRenderItem const &skybox,
        RenderDebugOptions      debug_options,
        bool                    prepare_pbr_ibl
    ) {
        if (state.asset_server == nullptr) {
            return false;
        }

        std::string const cache_key = skyboxTextureCacheKey(skybox);
        if (cache_key.empty() || state.failed_skybox_cache_keys.contains(cache_key)) {
            return false;
        }

        IblBackend const      requested_backend  = prepare_pbr_ibl ? debug_options.ibl_backend : IblBackend::Cpu;
        IblBakeSettings const requested_settings = defaultIblBakeSettings();
        bool const            resources_ready    = state.background_cubemap.isValid() &&
                                                   (!prepare_pbr_ibl ||
                                                    (state.diffuse_irradiance_cubemap.isValid() &&
                                                     state.specular_prefiltered_cubemap.isValid()));
        IblDirtyReason const  dirty_reason       = classifyIblDirtyReason({
            .active_source_key    = state.active_skybox_cache_key,
            .requested_source_key = cache_key,
            .active_backend       = state.active_ibl_backend,
            .requested_backend    = requested_backend,
            .active_settings      = state.active_bake_settings,
            .requested_settings   = requested_settings,
            .force_update         = debug_options.ibl_update == IblUpdateMode::Force,
            .resources_ready      = resources_ready,
        });
        if (dirty_reason == IblDirtyReason::None) {
            return true;
        }

        auto const bake_start = std::chrono::steady_clock::now();

        bool const use_gpu_ibl_backend = prepare_pbr_ibl && debug_options.ibl_backend == IblBackend::Gpu;
        if (use_gpu_ibl_backend) {
            DELTA_GRFX_LOG_INFO(
                "IBL GPU backend requested for '{}' dirty_reason={}.",
                cache_key,
                iblDirtyReasonName(dirty_reason)
            );
        }

        auto mark_prepared = [&](char const *source_kind) {
            ++state.generation_id;
            state.active_skybox_cache_key = cache_key;
            state.active_ibl_backend      = requested_backend;
            state.active_bake_settings    = requested_settings;

            rhi::Extent2D const background_extent =
                state.background_cubemap.isValid() ? state.background_cubemap.extent() : rhi::Extent2D{};
            rhi::Extent2D const        diffuse_extent = state.diffuse_irradiance_cubemap.isValid()
                                                          ? state.diffuse_irradiance_cubemap.extent()
                                                          : rhi::Extent2D{};
            rhi::TextureCubeView const specular_view  = state.specular_prefiltered_cubemap.isValid()
                                                          ? state.specular_prefiltered_cubemap.view()
                                                          : rhi::TextureCubeView{};
            core::u32 const            specular_mip_count =
                state.specular_prefiltered_cubemap.isValid() ? specular_view.mip_count : 0U;
            DELTA_GRFX_LOG_INFO(
                "Prepared IBL source={} backend={} dirty_reason={} duration_ms={:.2f} generation={} background={}x{} diffuse={}x{} specular={}x{} mips={}.",
                source_kind,
                iblBackendName(state.active_ibl_backend),
                iblDirtyReasonName(dirty_reason),
                elapsedMilliseconds(bake_start),
                state.generation_id,
                background_extent.width,
                background_extent.height,
                diffuse_extent.width,
                diffuse_extent.height,
                specular_view.extent.width,
                specular_view.extent.height,
                specular_mip_count
            );
        };

        if (!skybox.environment_map.canonical_uri.empty()) {
            asset::texture::HdrTextureAssetLoader const     loader{*state.asset_server};
            asset::texture::HdrTextureAssetLoadResult const hdr = loader.load(skybox.environment_map.canonical_uri);
            if (!core::ok(hdr)) {
                state.failed_skybox_cache_keys.insert(cache_key);
                DELTA_GRFX_LOG_ERROR(
                    "Failed to load HDRI environment '{}': {}",
                    skybox.environment_map.canonical_uri,
                    hdr.error().message
                );
                return false;
            }

            CpuCubemapImage const hdr_background = bakeEquirectangularHdrToCubemap({
                .source = &*hdr,
                .size   = kDefaultHdrBackgroundCubemapSize,
            });
            if (!hdr_background.isValid()) {
                state.failed_skybox_cache_keys.insert(cache_key);
                DELTA_GRFX_LOG_ERROR("Failed to bake HDRI environment cubemap '{}'.", cache_key);
                return false;
            }

            state.background_cubemap.destroy();
            state.diffuse_irradiance_cubemap.destroy();
            state.specular_prefiltered_cubemap.destroy();
            state.active_skybox_cache_key.clear();

            if (!uploadFloatCubemap(state.background_cubemap, hdr_background)) {
                state.failed_skybox_cache_keys.insert(cache_key);
                DELTA_GRFX_LOG_ERROR("Failed to upload HDRI background cubemap '{}'.", cache_key);
                return false;
            }

            if (!prepare_pbr_ibl) {
                mark_prepared("hdri-background");
                return true;
            }

            CpuCubemapImage const hdr_source = bakeEquirectangularHdrToCubemap({
                .source = &*hdr,
                .size   = kDefaultSpecularPrefilterBaseSize,
            });
            if (!hdr_source.isValid()) {
                state.background_cubemap.destroy();
                state.failed_skybox_cache_keys.insert(cache_key);
                DELTA_GRFX_LOG_ERROR("Failed to bake HDRI environment IBL cubemap '{}'.", cache_key);
                return false;
            }

            bool const gpu_diffuse_ready =
                use_gpu_ibl_backend && prepareGpuDiffuseIrradiance(state, state.background_cubemap);
            if (!gpu_diffuse_ready) {
                if (use_gpu_ibl_backend) {
                    DELTA_GRFX_LOG_WARN("GPU diffuse IBL bake failed for '{}'. Falling back to CPU bake.", cache_key);
                }
                CpuCubemapImage const irradiance = bakeDiffuseIrradiance({
                    .source      = &hdr_source,
                    .output_size = kDefaultDiffuseIrradianceSize,
                });
                if (!uploadDiffuseIrradianceCubemap(state.diffuse_irradiance_cubemap, irradiance)) {
                    state.background_cubemap.destroy();
                    state.failed_skybox_cache_keys.insert(cache_key);
                    DELTA_GRFX_LOG_ERROR("Failed to upload HDRI diffuse irradiance cubemap '{}'.", cache_key);
                    return false;
                }
            }

            bool const gpu_specular_ready =
                use_gpu_ibl_backend && prepareGpuSpecularPrefilter(state, state.background_cubemap);
            if (!gpu_specular_ready) {
                if (use_gpu_ibl_backend) {
                    DELTA_GRFX_LOG_WARN("GPU specular IBL bake failed for '{}'. Falling back to CPU bake.", cache_key);
                }
                CpuSpecularPrefilteredCubemap const specular_prefilter = bakeSpecularPrefilterFromSource(hdr_source);
                if (!uploadSpecularPrefilteredCubemap(state.specular_prefiltered_cubemap, specular_prefilter)) {
                    state.background_cubemap.destroy();
                    state.diffuse_irradiance_cubemap.destroy();
                    state.specular_prefiltered_cubemap.destroy();
                    state.failed_skybox_cache_keys.insert(cache_key);
                    DELTA_GRFX_LOG_ERROR("Failed to upload HDRI specular prefiltered cubemap '{}'.", cache_key);
                    return false;
                }
            }

            mark_prepared("hdri");
            return true;
        }

        LoadedSkyboxFaces                              loaded_faces;
        asset::texture::TextureAssetLoader const       loader{*state.asset_server};
        std::array<asset::texture::TextureAssetRef, 6> face_refs = skyboxFaces(skybox);
        for (core::usize index = 0; index < face_refs.size(); ++index) {
            asset::texture::TextureAssetLoadResult face = loader.load(face_refs[index]);
            if (!core::ok(face)) {
                state.failed_skybox_cache_keys.insert(cache_key);
                DELTA_GRFX_LOG_ERROR(
                    "Failed to load IBL skybox face '{}': {}",
                    face_refs[index].canonical_uri,
                    face.error().message
                );
                return false;
            }
            loaded_faces.faces[index] = std::move(*face);
        }

        rhi::TextureCubeFaceDesc const first_face{
            .width     = loaded_faces.faces.front().width,
            .height    = loaded_faces.faces.front().height,
            .pixels    = loaded_faces.faces.front().pixels.data(),
            .transform = skyboxFaceTransform(0U),
        };
        loaded_faces.extent = rhi::swapsTextureAxes(first_face.transform)
                                ? rhi::Extent2D{.width = first_face.height, .height = first_face.width}
                                : rhi::Extent2D{.width = first_face.width, .height = first_face.height};
        if (loaded_faces.extent.width <= 0 || loaded_faces.extent.width != loaded_faces.extent.height) {
            state.failed_skybox_cache_keys.insert(cache_key);
            return false;
        }

        state.background_cubemap.destroy();
        state.diffuse_irradiance_cubemap.destroy();
        state.specular_prefiltered_cubemap.destroy();
        state.active_skybox_cache_key.clear();
        if (!uploadBackgroundCubemap(state.background_cubemap, loaded_faces)) {
            state.failed_skybox_cache_keys.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Failed to upload IBL background cubemap '{}'.", cache_key);
            return false;
        }

        if (!prepare_pbr_ibl) {
            mark_prepared("skybox-background");
            return true;
        }

        bool const gpu_diffuse_ready =
            use_gpu_ibl_backend && prepareGpuDiffuseIrradiance(state, state.background_cubemap);
        if (!gpu_diffuse_ready) {
            if (use_gpu_ibl_backend) {
                DELTA_GRFX_LOG_WARN("GPU diffuse IBL bake failed for '{}'. Falling back to CPU bake.", cache_key);
            }
            CpuCubemapImage const diffuse_source_cubemap = makeIrradianceSourceCubemap(loaded_faces);
            CpuCubemapImage const irradiance             = bakeDiffuseIrradiance({
                .source      = &diffuse_source_cubemap,
                .output_size = kDefaultDiffuseIrradianceSize,
            });
            if (!uploadDiffuseIrradianceCubemap(state.diffuse_irradiance_cubemap, irradiance)) {
                state.background_cubemap.destroy();
                state.specular_prefiltered_cubemap.destroy();
                state.failed_skybox_cache_keys.insert(cache_key);
                DELTA_GRFX_LOG_ERROR("Failed to upload IBL diffuse irradiance cubemap '{}'.", cache_key);
                return false;
            }
        }

        bool const gpu_specular_ready =
            use_gpu_ibl_backend && prepareGpuSpecularPrefilter(state, state.background_cubemap);
        if (!gpu_specular_ready) {
            if (use_gpu_ibl_backend) {
                DELTA_GRFX_LOG_WARN("GPU specular IBL bake failed for '{}'. Falling back to CPU bake.", cache_key);
            }
            CpuCubemapImage const specular_source_cubemap =
                makeLinearCpuCubemap(loaded_faces, kDefaultSpecularPrefilterBaseSize);
            CpuSpecularPrefilteredCubemap const specular_prefilter =
                bakeSpecularPrefilterFromSource(specular_source_cubemap);
            if (!uploadSpecularPrefilteredCubemap(state.specular_prefiltered_cubemap, specular_prefilter)) {
                state.background_cubemap.destroy();
                state.diffuse_irradiance_cubemap.destroy();
                state.specular_prefiltered_cubemap.destroy();
                state.failed_skybox_cache_keys.insert(cache_key);
                DELTA_GRFX_LOG_ERROR("Failed to upload IBL specular prefiltered cubemap '{}'.", cache_key);
                return false;
            }
        }

        mark_prepared("skybox");
        return true;
    }

} // namespace delta::grfx::render
