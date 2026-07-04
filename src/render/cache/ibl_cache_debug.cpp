#include "render/cache/ibl_cache_internal.hpp"

namespace delta::grfx::render {

    void registerIblDebugResources(
        IblCacheState const &state,
        FrameDebugRegistry  &debug_registry,
        bool                 include_skybox_resources,
        bool                 include_pbr_resources
    ) {
        if (state.fallback_black_cubemap.isValid()) {
            rhi::Extent2D const        extent = state.fallback_black_cubemap.extent();
            rhi::TextureCubeView const view   = state.fallback_black_cubemap.view();
            (void) debug_registry.registerTextureResource(
                {
                    .name   = "ibl.black_fallback_cubemap",
                    .kind   = DebugInspectableResourceKind::TextureCube,
                    .format = rhi::TextureFormat::R8G8B8A8Srgb,
                    .width  = static_cast<core::u32>(extent.width),
                    .height = static_cast<core::u32>(extent.height),
                    .layers = 6,
                    .mips   = view.mip_count,
                },
                {
                    .texture      = {},
                    .texture_cube = view,
                }
            );
        }

        rhi::TextureCube const *debug_specular_prefilter =
            include_pbr_resources
                ? (state.specular_prefiltered_cubemap.isValid()
                       ? &state.specular_prefiltered_cubemap
                       : (state.fallback_black_cubemap.isValid() ? &state.fallback_black_cubemap : nullptr))
                : nullptr;
        if (debug_specular_prefilter != nullptr) {
            rhi::Extent2D const        extent = debug_specular_prefilter->extent();
            rhi::TextureCubeView const view   = debug_specular_prefilter->view();
            (void) debug_registry.registerTextureResource(
                {
                    .name   = "ibl.specular_prefiltered_cubemap",
                    .kind   = DebugInspectableResourceKind::TextureCube,
                    .format = view.format,
                    .width  = static_cast<core::u32>(extent.width),
                    .height = static_cast<core::u32>(extent.height),
                    .layers = 6,
                    .mips   = view.mip_count,
                },
                {
                    .texture      = {},
                    .texture_cube = view,
                }
            );
        }

        rhi::Texture2D const *debug_brdf_lut =
            include_pbr_resources
                ? (state.specular_brdf_lut.isValid()
                       ? &state.specular_brdf_lut
                       : (state.fallback_brdf_lut.isValid() ? &state.fallback_brdf_lut : nullptr))
                : nullptr;
        if (debug_brdf_lut != nullptr) {
            rhi::Extent2D const      extent = debug_brdf_lut->extent();
            rhi::Texture2DView const view   = debug_brdf_lut->view();
            (void) debug_registry.registerTextureResource(
                {
                    .name   = "ibl.specular_brdf_lut",
                    .kind   = DebugInspectableResourceKind::Texture2D,
                    .format = view.format,
                    .width  = static_cast<core::u32>(extent.width),
                    .height = static_cast<core::u32>(extent.height),
                    .layers = 1,
                    .mips   = view.mip_count,
                },
                {
                    .texture      = view,
                    .texture_cube = {},
                }
            );
        }

        if (include_skybox_resources && state.background_cubemap.isValid()) {
            rhi::Extent2D const        extent = state.background_cubemap.extent();
            rhi::TextureCubeView const view   = state.background_cubemap.view();
            (void) debug_registry.registerTextureResource(
                {
                    .name   = "ibl.background_cubemap",
                    .kind   = DebugInspectableResourceKind::TextureCube,
                    .format = view.format,
                    .width  = static_cast<core::u32>(extent.width),
                    .height = static_cast<core::u32>(extent.height),
                    .layers = 6,
                    .mips   = view.mip_count,
                },
                {
                    .texture      = {},
                    .texture_cube = view,
                }
            );
        }

        if (include_pbr_resources && include_skybox_resources && state.diffuse_irradiance_cubemap.isValid()) {
            rhi::Extent2D const        extent = state.diffuse_irradiance_cubemap.extent();
            rhi::TextureCubeView const view   = state.diffuse_irradiance_cubemap.view();
            (void) debug_registry.registerTextureResource(
                {
                    .name   = "ibl.diffuse_irradiance_cubemap",
                    .kind   = DebugInspectableResourceKind::TextureCube,
                    .format = rhi::TextureFormat::R16G16B16A16Float,
                    .width  = static_cast<core::u32>(extent.width),
                    .height = static_cast<core::u32>(extent.height),
                    .layers = 6,
                    .mips   = view.mip_count,
                },
                {
                    .texture      = {},
                    .texture_cube = view,
                }
            );
        }
    }

} // namespace delta::grfx::render
