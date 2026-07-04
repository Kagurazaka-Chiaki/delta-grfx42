#include "render/cache/ibl_cache.hpp"

#include "render/cache/ibl_cache_internal.hpp"

#include <array>
#include <memory>

namespace delta::grfx::render {

    IblCache::IblCache()
        : state_(std::make_unique<IblCacheState>()) {
    }

    IblCache::~IblCache() = default;

    core::Status IblCache::initialize(asset::AssetServer const &asset_server) {
        return initializeIblCacheState(*state_, asset_server);
    }

    void IblCache::shutdown() {
        shutdownIblCacheState(*state_);
    }

    PreparedIblEnvironment IblCache::prepare(
        RenderFrameData const &frame_data,
        FrameDebugRegistry    &debug_registry,
        RenderDebugOptions     debug_options,
        bool                   prepare_pbr_ibl
    ) {
        IblCacheState &state = *state_;

        bool const has_brdf_lut = prepare_pbr_ibl && prepareSpecularBrdfLut(state);
        bool const has_prepared_skybox =
            frame_data.skybox.has_value() && frame_data.skybox->enabled &&
            prepareSkyboxCubemaps(state, *frame_data.skybox, debug_options, prepare_pbr_ibl);
        bool const has_diffuse_irradiance =
            prepare_pbr_ibl && has_prepared_skybox && state.diffuse_irradiance_cubemap.isValid();
        bool const has_specular_prefilter =
            prepare_pbr_ibl && has_prepared_skybox && state.specular_prefiltered_cubemap.isValid();

        rhi::TextureCube const *fallback_black =
            state.fallback_black_cubemap.isValid() ? &state.fallback_black_cubemap : nullptr;
        rhi::Texture2D const *fallback_brdf =
            prepare_pbr_ibl && state.fallback_brdf_lut.isValid() ? &state.fallback_brdf_lut : nullptr;
        rhi::TextureCube const *diffuse_irradiance = has_diffuse_irradiance
                                                       ? &state.diffuse_irradiance_cubemap
                                                       : (prepare_pbr_ibl ? fallback_black : nullptr);
        rhi::TextureCube const *specular_prefilter = has_specular_prefilter
                                                       ? &state.specular_prefiltered_cubemap
                                                       : (prepare_pbr_ibl ? fallback_black : nullptr);
        rhi::Texture2D const   *specular_brdf =
            prepare_pbr_ibl && state.specular_brdf_lut.isValid() ? &state.specular_brdf_lut : fallback_brdf;
        core::u32 const specular_mip_count =
            has_specular_prefilter
                ? state.specular_prefiltered_cubemap.mipCount()
                : (prepare_pbr_ibl && fallback_black != nullptr ? fallback_black->mipCount() : 0U);

        PreparedIblEnvironment environment{
            .has_background               = has_prepared_skybox && state.background_cubemap.isValid(),
            .has_diffuse_irradiance       = has_diffuse_irradiance,
            .has_specular_ibl             = has_specular_prefilter && has_brdf_lut,
            .state                        = has_prepared_skybox ? IblPreparedState::Ready : IblPreparedState::NotReady,
            .background_cubemap           = has_prepared_skybox && state.background_cubemap.isValid()
                                              ? &state.background_cubemap
                                              : nullptr,
            .diffuse_irradiance_cubemap   = diffuse_irradiance,
            .specular_prefiltered_cubemap = specular_prefilter,
            .specular_brdf_lut            = specular_brdf,
            .fallback_black_cubemap       = fallback_black,
            .fallback_brdf_lut            = fallback_brdf,
            .diffuse_intensity            = frame_data.environment.diffuse_intensity,
            .specular_intensity           = frame_data.environment.specular_intensity,
            .specular_mip_count           = specular_mip_count,
            .generation_id                = has_prepared_skybox ? state.generation_id : 0,
            .update_policy                = {},
        };

        registerIblDebugResources(state, debug_registry, has_prepared_skybox, prepare_pbr_ibl);
        return environment;
    }

    core::Status initializeIblCacheState(IblCacheState &state, asset::AssetServer const &asset_server) {
        state.asset_server = &asset_server;
        if (state.fallback_black_cubemap.isValid()) {
            return {};
        }

        std::array<core::u8, 4> const black_pixel{0, 0, 0, 255};
        rhi::TextureCubeDesc          desc{};
        desc.format = rhi::TextureFormat::R8G8B8A8Srgb;
        for (rhi::TextureCubeFaceDesc &face: desc.faces) {
            face = rhi::TextureCubeFaceDesc{
                .width  = 1,
                .height = 1,
                .pixels = black_pixel.data(),
            };
        }

        core::Status const fallback_cube_status = state.fallback_black_cubemap.create(desc);
        if (!core::ok(fallback_cube_status)) {
            return core::fail(fallback_cube_status.error());
        }
        return {};
    }

    void shutdownIblCacheState(IblCacheState &state) {
        state.failed_skybox_cache_keys.clear();
        state.active_skybox_cache_key.clear();
        state.diffuse_irradiance_cubemap.destroy();
        state.specular_prefiltered_cubemap.destroy();
        state.background_cubemap.destroy();
        state.diffuse_irradiance_pipeline.destroy();
        state.specular_prefilter_pipeline.destroy();
        state.specular_brdf_lut.destroy();
        state.fallback_brdf_lut.destroy();
        state.fallback_black_cubemap.destroy();
        state.asset_server = nullptr;
    }

} // namespace delta::grfx::render
