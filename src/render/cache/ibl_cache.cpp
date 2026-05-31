#include "render/cache/ibl_cache.hpp"

#include "asset/asset_server.hpp"
#include "asset/texture/hdr_texture_loader.hpp"
#include "asset/texture/texture_asset.hpp"
#include "asset/texture/texture_loader.hpp"
#include "core/float16.hpp"
#include "core/logger.hpp"
#include "core/types.hpp"
#include "render/ibl/cubemap_face.hpp"
#include "render/ibl/cubemap_pixels.hpp"
#include "render/ibl/diffuse_irradiance_bake.hpp"
#include "render/ibl/equirectangular_cubemap.hpp"
#include "render/ibl/skybox_faces.hpp"
#include "render/ibl/specular_brdf_lut_bake.hpp"
#include "render/ibl/specular_prefilter_bake.hpp"
#include "render/item/skybox_item.hpp"
#include "rhi/texture.hpp"
#include "rhi/texture_transform.hpp"

#include <array>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] bool uploadBackgroundCubemap(rhi::TextureCube &texture, LoadedSkyboxFaces const &loaded_faces) {
            rhi::TextureCubeDesc desc{};
            desc.format = rhi::TextureFormat::R8G8B8A8Srgb;
            for (core::usize index = 0; index < loaded_faces.faces.size(); ++index) {
                asset::texture::TextureAsset const &face = loaded_faces.faces[index];
                desc.faces[index]                        = rhi::TextureCubeFaceDesc{
                    .width     = face.width,
                    .height    = face.height,
                    .pixels    = face.pixels.data(),
                    .transform = skyboxFaceTransform(index),
                };
            }

            return core::ok(texture.create(desc));
        }

        [[nodiscard]] core::u32 cpuCubemapFaceIndexForRhiUpload(core::u32 upload_face_index) noexcept {
            switch (upload_face_index) {
                case 4U:
                    return cubemapFaceIndex(CubemapFace::NegativeZ);
                case 5U:
                    return cubemapFaceIndex(CubemapFace::PositiveZ);
                default:
                    return upload_face_index;
            }
        }

        [[nodiscard]] bool uploadDiffuseIrradianceCubemap(rhi::TextureCube &texture, CpuCubemapImage const &image) {
            if (!image.isValid()) {
                return false;
            }

            std::array<std::vector<core::u16>, kCubemapFaceCount> face_pixels;
            rhi::TextureCubeDesc                                  desc{};
            desc.format = rhi::TextureFormat::R16G16B16A16Float;
            for (core::u32 upload_face_index = 0; upload_face_index < kCubemapFaceCount; ++upload_face_index) {
                core::u32 const source_face_index = cpuCubemapFaceIndexForRhiUpload(upload_face_index);
                writeR16G16B16A16Float(face_pixels[upload_face_index], image, source_face_index);
                desc.faces[upload_face_index] = rhi::TextureCubeFaceDesc{
                    .width     = static_cast<core::i32>(image.size),
                    .height    = static_cast<core::i32>(image.size),
                    .pixels    = face_pixels[upload_face_index].data(),
                    .transform = rhi::TextureD4Transform::Identity,
                };
            }

            return core::ok(texture.create(desc));
        }

        [[nodiscard]] bool uploadFloatCubemap(rhi::TextureCube &texture, CpuCubemapImage const &image) {
            if (!image.isValid()) {
                return false;
            }

            std::array<std::vector<core::u16>, kCubemapFaceCount> face_pixels;
            rhi::TextureCubeDesc                                  desc{};
            desc.format = rhi::TextureFormat::R16G16B16A16Float;
            for (core::u32 upload_face_index = 0; upload_face_index < kCubemapFaceCount; ++upload_face_index) {
                core::u32 const source_face_index = cpuCubemapFaceIndexForRhiUpload(upload_face_index);
                writeR16G16B16A16Float(face_pixels[upload_face_index], image, source_face_index);
                desc.faces[upload_face_index] = rhi::TextureCubeFaceDesc{
                    .width     = static_cast<core::i32>(image.size),
                    .height    = static_cast<core::i32>(image.size),
                    .pixels    = face_pixels[upload_face_index].data(),
                    .transform = rhi::TextureD4Transform::Identity,
                };
            }

            return core::ok(texture.create(desc));
        }

        [[nodiscard]] bool uploadSpecularPrefilteredCubemap(
            rhi::TextureCube                    &texture,
            CpuSpecularPrefilteredCubemap const &image
        ) {
            if (!image.isValid()) {
                return false;
            }

            std::vector<std::array<std::vector<core::u16>, kCubemapFaceCount>> mip_pixels(image.mipCount());
            std::vector<rhi::TextureCubeMipDesc>                               additional_mips;
            additional_mips.resize(image.mipCount() > 0U ? image.mipCount() - 1U : 0U);

            rhi::TextureCubeDesc desc{};
            desc.format = rhi::TextureFormat::R16G16B16A16Float;
            for (core::u32 upload_face_index = 0; upload_face_index < kCubemapFaceCount; ++upload_face_index) {
                core::u32 const source_face_index = cpuCubemapFaceIndexForRhiUpload(upload_face_index);
                writeR16G16B16A16Float(mip_pixels[0U][upload_face_index], image, 0U, source_face_index);
                desc.faces[upload_face_index] = rhi::TextureCubeFaceDesc{
                    .width     = static_cast<core::i32>(image.mips[0U].size),
                    .height    = static_cast<core::i32>(image.mips[0U].size),
                    .pixels    = mip_pixels[0U][upload_face_index].data(),
                    .transform = rhi::TextureD4Transform::Identity,
                };
            }

            for (core::u32 mip_index = 1U; mip_index < image.mipCount(); ++mip_index) {
                rhi::TextureCubeMipDesc &mip_desc = additional_mips[mip_index - 1U];
                for (core::u32 upload_face_index = 0; upload_face_index < kCubemapFaceCount; ++upload_face_index) {
                    core::u32 const source_face_index = cpuCubemapFaceIndexForRhiUpload(upload_face_index);
                    writeR16G16B16A16Float(
                        mip_pixels[mip_index][upload_face_index],
                        image,
                        mip_index,
                        source_face_index
                    );
                    mip_desc.faces[upload_face_index] = rhi::TextureCubeFaceDesc{
                        .width     = static_cast<core::i32>(image.mips[mip_index].size),
                        .height    = static_cast<core::i32>(image.mips[mip_index].size),
                        .pixels    = mip_pixels[mip_index][upload_face_index].data(),
                        .transform = rhi::TextureD4Transform::Identity,
                    };
                }
            }

            desc.additional_mips = std::span{additional_mips.data(), additional_mips.size()};
            return core::ok(texture.create(desc));
        }

        [[nodiscard]] core::Status createFallbackBrdfLut(rhi::Texture2D &texture) {
            std::array<core::u16, 4> const pixel{
                core::floatToHalfBits(0.0F),
                core::floatToHalfBits(0.0F),
                core::floatToHalfBits(0.0F),
                core::floatToHalfBits(1.0F),
            };
            return texture.create({
                .width           = 1,
                .height          = 1,
                .format          = rhi::TextureFormat::R16G16B16A16Float,
                .pixels          = pixel.data(),
                .transform       = rhi::TextureD4Transform::Identity,
                .additional_mips = {},
                .generate_mips   = false,
            });
        }

        [[nodiscard]] bool uploadSpecularBrdfLut(rhi::Texture2D &texture, CpuSpecularBrdfLutImage const &image) {
            if (!image.isValid()) {
                return false;
            }

            std::vector<core::u16> pixels;
            writeR16G16B16A16Float(pixels, image);
            if (pixels.empty()) {
                return false;
            }

            return core::ok(texture.create({
                .width           = static_cast<core::i32>(image.size),
                .height          = static_cast<core::i32>(image.size),
                .format          = rhi::TextureFormat::R16G16B16A16Float,
                .pixels          = pixels.data(),
                .transform       = rhi::TextureD4Transform::Identity,
                .additional_mips = {},
                .generate_mips   = false,
            }));
        }

        [[nodiscard]] CpuSpecularPrefilteredCubemap bakeSpecularPrefilterFromSource(CpuCubemapImage const &source) {
            return bakeSpecularPrefilteredCubemap({
                .source       = &source,
                .base_size    = kDefaultSpecularPrefilterBaseSize,
                .mip_count    = kDefaultSpecularPrefilterMipCount,
                .sample_count = kDefaultSpecularPrefilterSampleCount,
            });
        }

        inline constexpr core::u32 kDefaultHdrBackgroundCubemapSize = 512;

    } // namespace

    core::Status IblCache::initialize(asset::AssetServer const &asset_server) {
        asset_server_ = &asset_server;
        if (fallback_black_cubemap_.isValid() && fallback_brdf_lut_.isValid() && specular_brdf_lut_.isValid()) {
            return {};
        }

        if (!fallback_black_cubemap_.isValid()) {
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

            core::Status const fallback_cube_status = fallback_black_cubemap_.create(desc);
            if (!core::ok(fallback_cube_status)) {
                return core::fail(fallback_cube_status.error());
            }
        }

        if (!fallback_brdf_lut_.isValid()) {
            core::Status const fallback_lut_status = createFallbackBrdfLut(fallback_brdf_lut_);
            if (!core::ok(fallback_lut_status)) {
                return core::fail(fallback_lut_status.error());
            }
        }

        if (!specular_brdf_lut_.isValid()) {
            CpuSpecularBrdfLutImage const brdf_lut = bakeSpecularBrdfLut();
            if (!uploadSpecularBrdfLut(specular_brdf_lut_, brdf_lut)) {
                DELTA_GRFX_LOG_WARN("Failed to bake or upload specular BRDF LUT. Falling back to 1x1 LUT.");
            }
        }

        return {};
    }

    void IblCache::shutdown() {
        failed_skybox_cache_keys_.clear();
        active_skybox_cache_key_.clear();
        diffuse_irradiance_cubemap_.destroy();
        specular_prefiltered_cubemap_.destroy();
        background_cubemap_.destroy();
        specular_brdf_lut_.destroy();
        fallback_brdf_lut_.destroy();
        fallback_black_cubemap_.destroy();
        asset_server_ = nullptr;
    }

    PreparedIblEnvironment IblCache::prepare(
        RenderFrameData const &frame_data,
        FrameDebugRegistry    &debug_registry
    ) {
        bool const has_prepared_skybox =
            frame_data.skybox.has_value() && frame_data.skybox->enabled && prepareSkyboxCubemaps(*frame_data.skybox);

        PreparedIblEnvironment environment{
            .has_background               = has_prepared_skybox && background_cubemap_.isValid(),
            .has_diffuse_irradiance       = has_prepared_skybox && diffuse_irradiance_cubemap_.isValid(),
            .has_specular_ibl             = has_prepared_skybox && specular_prefiltered_cubemap_.isValid() &&
                                            specular_brdf_lut_.isValid(),
            .background_cubemap           = has_prepared_skybox && background_cubemap_.isValid() ? &background_cubemap_ : nullptr,
            .diffuse_irradiance_cubemap   = has_prepared_skybox && diffuse_irradiance_cubemap_.isValid()
                                              ? &diffuse_irradiance_cubemap_
                                              : (fallback_black_cubemap_.isValid() ? &fallback_black_cubemap_ : nullptr),
            .specular_prefiltered_cubemap = has_prepared_skybox && specular_prefiltered_cubemap_.isValid()
                                              ? &specular_prefiltered_cubemap_
                                              : (fallback_black_cubemap_.isValid() ? &fallback_black_cubemap_ : nullptr),
            .specular_brdf_lut            = specular_brdf_lut_.isValid()
                                              ? &specular_brdf_lut_
                                              : (fallback_brdf_lut_.isValid() ? &fallback_brdf_lut_ : nullptr),
            .fallback_black_cubemap       = fallback_black_cubemap_.isValid() ? &fallback_black_cubemap_ : nullptr,
            .fallback_brdf_lut            = fallback_brdf_lut_.isValid() ? &fallback_brdf_lut_ : nullptr,
            .diffuse_intensity            = frame_data.environment.diffuse_intensity,
            .specular_intensity           = frame_data.environment.specular_intensity,
            .specular_mip_count           = has_prepared_skybox && specular_prefiltered_cubemap_.isValid()
                                              ? specular_prefiltered_cubemap_.mipCount()
                                              : (fallback_black_cubemap_.isValid() ? fallback_black_cubemap_.mipCount() : 0U),
        };

        registerDebugResources(debug_registry, has_prepared_skybox);
        return environment;
    }

    bool IblCache::prepareSkyboxCubemaps(SkyboxRenderItem const &skybox) {
        if (asset_server_ == nullptr) {
            return false;
        }

        std::string const cache_key = skyboxTextureCacheKey(skybox);
        if (cache_key.empty() || failed_skybox_cache_keys_.contains(cache_key)) {
            return false;
        }
        if (cache_key == active_skybox_cache_key_ && background_cubemap_.isValid() &&
            diffuse_irradiance_cubemap_.isValid() && specular_prefiltered_cubemap_.isValid()) {
            return true;
        }

        if (!skybox.environment_map.canonical_uri.empty()) {
            asset::texture::HdrTextureAssetLoader const     loader{*asset_server_};
            asset::texture::HdrTextureAssetLoadResult const hdr = loader.load(skybox.environment_map.canonical_uri);
            if (!core::ok(hdr)) {
                failed_skybox_cache_keys_.insert(cache_key);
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
            CpuCubemapImage const hdr_source     = bakeEquirectangularHdrToCubemap({
                .source = &*hdr,
                .size   = kDefaultSpecularPrefilterBaseSize,
            });
            if (!hdr_background.isValid() || !hdr_source.isValid()) {
                failed_skybox_cache_keys_.insert(cache_key);
                DELTA_GRFX_LOG_ERROR("Failed to bake HDRI environment cubemap '{}'.", cache_key);
                return false;
            }

            background_cubemap_.destroy();
            diffuse_irradiance_cubemap_.destroy();
            specular_prefiltered_cubemap_.destroy();
            active_skybox_cache_key_.clear();

            if (!uploadFloatCubemap(background_cubemap_, hdr_background)) {
                failed_skybox_cache_keys_.insert(cache_key);
                DELTA_GRFX_LOG_ERROR("Failed to upload HDRI background cubemap '{}'.", cache_key);
                return false;
            }

            CpuCubemapImage const irradiance = bakeDiffuseIrradiance({
                .source      = &hdr_source,
                .output_size = kDefaultDiffuseIrradianceSize,
            });
            if (!uploadDiffuseIrradianceCubemap(diffuse_irradiance_cubemap_, irradiance)) {
                background_cubemap_.destroy();
                failed_skybox_cache_keys_.insert(cache_key);
                DELTA_GRFX_LOG_ERROR("Failed to upload HDRI diffuse irradiance cubemap '{}'.", cache_key);
                return false;
            }

            CpuSpecularPrefilteredCubemap const specular_prefilter = bakeSpecularPrefilterFromSource(hdr_source);
            if (!uploadSpecularPrefilteredCubemap(specular_prefiltered_cubemap_, specular_prefilter)) {
                background_cubemap_.destroy();
                diffuse_irradiance_cubemap_.destroy();
                specular_prefiltered_cubemap_.destroy();
                failed_skybox_cache_keys_.insert(cache_key);
                DELTA_GRFX_LOG_ERROR("Failed to upload HDRI specular prefiltered cubemap '{}'.", cache_key);
                return false;
            }

            active_skybox_cache_key_ = cache_key;
            DELTA_GRFX_LOG_INFO("Prepared HDRI preview environment '{}'.", skybox.environment_map.canonical_uri);
            return true;
        }

        LoadedSkyboxFaces                              loaded_faces;
        asset::texture::TextureAssetLoader const       loader{*asset_server_};
        std::array<asset::texture::TextureAssetRef, 6> face_refs = skyboxFaces(skybox);
        for (core::usize index = 0; index < face_refs.size(); ++index) {
            asset::texture::TextureAssetLoadResult face = loader.load(face_refs[index]);
            if (!core::ok(face)) {
                failed_skybox_cache_keys_.insert(cache_key);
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
            failed_skybox_cache_keys_.insert(cache_key);
            return false;
        }

        background_cubemap_.destroy();
        diffuse_irradiance_cubemap_.destroy();
        specular_prefiltered_cubemap_.destroy();
        active_skybox_cache_key_.clear();
        if (!uploadBackgroundCubemap(background_cubemap_, loaded_faces)) {
            failed_skybox_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Failed to upload IBL background cubemap '{}'.", cache_key);
            return false;
        }

        CpuCubemapImage const diffuse_source_cubemap = makeIrradianceSourceCubemap(loaded_faces);
        CpuCubemapImage const irradiance             = bakeDiffuseIrradiance({
            .source      = &diffuse_source_cubemap,
            .output_size = kDefaultDiffuseIrradianceSize,
        });
        if (!uploadDiffuseIrradianceCubemap(diffuse_irradiance_cubemap_, irradiance)) {
            background_cubemap_.destroy();
            specular_prefiltered_cubemap_.destroy();
            failed_skybox_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Failed to upload IBL diffuse irradiance cubemap '{}'.", cache_key);
            return false;
        }

        CpuCubemapImage const specular_source_cubemap =
            makeLinearCpuCubemap(loaded_faces, kDefaultSpecularPrefilterBaseSize);
        CpuSpecularPrefilteredCubemap const specular_prefilter =
            bakeSpecularPrefilterFromSource(specular_source_cubemap);
        if (!uploadSpecularPrefilteredCubemap(specular_prefiltered_cubemap_, specular_prefilter)) {
            background_cubemap_.destroy();
            diffuse_irradiance_cubemap_.destroy();
            specular_prefiltered_cubemap_.destroy();
            failed_skybox_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Failed to upload IBL specular prefiltered cubemap '{}'.", cache_key);
            return false;
        }

        active_skybox_cache_key_ = cache_key;
        return true;
    }

    void IblCache::registerDebugResources(FrameDebugRegistry &debug_registry, bool include_skybox_resources) const {
        if (fallback_black_cubemap_.isValid()) {
            rhi::Extent2D const        extent = fallback_black_cubemap_.extent();
            rhi::TextureCubeView const view   = fallback_black_cubemap_.view();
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
            specular_prefiltered_cubemap_.isValid() ? &specular_prefiltered_cubemap_
                                                    : (fallback_black_cubemap_.isValid() ? &fallback_black_cubemap_ : nullptr);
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
            specular_brdf_lut_.isValid() ? &specular_brdf_lut_ : (fallback_brdf_lut_.isValid() ? &fallback_brdf_lut_ : nullptr);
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

        if (include_skybox_resources && background_cubemap_.isValid()) {
            rhi::Extent2D const        extent = background_cubemap_.extent();
            rhi::TextureCubeView const view   = background_cubemap_.view();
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

        if (include_skybox_resources && diffuse_irradiance_cubemap_.isValid()) {
            rhi::Extent2D const        extent = diffuse_irradiance_cubemap_.extent();
            rhi::TextureCubeView const view   = diffuse_irradiance_cubemap_.view();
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
