#ifndef DELTA_GRFX_RENDER_CACHE_IBL_CACHE_INTERNAL_HPP
#define DELTA_GRFX_RENDER_CACHE_IBL_CACHE_INTERNAL_HPP

#include "core/result.hpp"
#include "core/types.hpp"
#include "render/core/debug_options.hpp"
#include "render/debug/frame_debug_registry.hpp"
#include "render/ibl/cubemap_pixels.hpp"
#include "render/ibl/ibl_dirty_policy.hpp"
#include "render/ibl/prepared_ibl_environment.hpp"
#include "render/ibl/skybox_faces.hpp"
#include "render/ibl/specular_prefilter_bake.hpp"
#include "render/item/skybox_item.hpp"
#include "rhi/compute_pipeline.hpp"
#include "rhi/texture.hpp"

#include <string>
#include <unordered_set>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::render {

    struct IblCacheState {
        asset::AssetServer const       *asset_server = nullptr;
        rhi::TextureCube                fallback_black_cubemap;
        rhi::Texture2D                  fallback_brdf_lut;
        rhi::Texture2D                  specular_brdf_lut;
        rhi::TextureCube                background_cubemap;
        rhi::TextureCube                diffuse_irradiance_cubemap;
        rhi::TextureCube                specular_prefiltered_cubemap;
        rhi::ComputePipeline            diffuse_irradiance_pipeline;
        rhi::ComputePipeline            specular_prefilter_pipeline;
        std::string                     active_skybox_cache_key;
        IblBackend                      active_ibl_backend = IblBackend::Cpu;
        IblBakeSettings                 active_bake_settings;
        core::u64                       generation_id = 0;
        std::unordered_set<std::string> failed_skybox_cache_keys;
    };

    inline constexpr core::u32 kGpuDiffuseIrradianceSampleSize = 64;

    [[nodiscard]] constexpr IblBakeSettings defaultIblBakeSettings() noexcept {
        return {
            .diffuse_size          = kDefaultDiffuseIrradianceSize,
            .diffuse_sample_count  = kGpuDiffuseIrradianceSampleSize,
            .specular_base_size    = kDefaultSpecularPrefilterBaseSize,
            .specular_mip_count    = kDefaultSpecularPrefilterMipCount,
            .specular_sample_count = kDefaultSpecularPrefilterSampleCount,
        };
    }

    [[nodiscard]] core::Status initializeIblCacheState(
        IblCacheState            &state,
        asset::AssetServer const &asset_server
    );
    void shutdownIblCacheState(IblCacheState &state);

    [[nodiscard]] bool prepareSpecularBrdfLut(IblCacheState &state);
    [[nodiscard]] bool prepareGpuDiffuseIrradiance(IblCacheState &state, rhi::TextureCube const &source_cubemap);
    [[nodiscard]] bool prepareGpuSpecularPrefilter(IblCacheState &state, rhi::TextureCube const &source_cubemap);
    [[nodiscard]] bool prepareSkyboxCubemaps(
        IblCacheState          &state,
        SkyboxRenderItem const &skybox,
        RenderDebugOptions      debug_options,
        bool                    prepare_pbr_ibl
    );
    void registerIblDebugResources(
        IblCacheState const &state,
        FrameDebugRegistry  &debug_registry,
        bool                 include_skybox_resources,
        bool                 include_pbr_resources
    );

    [[nodiscard]] bool uploadBackgroundCubemap(rhi::TextureCube &texture, LoadedSkyboxFaces const &loaded_faces);
    [[nodiscard]] bool uploadDiffuseIrradianceCubemap(rhi::TextureCube &texture, CpuCubemapImage const &image);
    [[nodiscard]] bool uploadFloatCubemap(rhi::TextureCube &texture, CpuCubemapImage const &image);
    [[nodiscard]] bool uploadSpecularPrefilteredCubemap(
        rhi::TextureCube                    &texture,
        CpuSpecularPrefilteredCubemap const &image
    );
    [[nodiscard]] CpuSpecularPrefilteredCubemap bakeSpecularPrefilterFromSource(CpuCubemapImage const &source);

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_CACHE_IBL_CACHE_INTERNAL_HPP
