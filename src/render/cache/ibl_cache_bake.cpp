#include "asset/asset_server.hpp"
#include "asset/texture/texture_asset.hpp"
#include "core/float16.hpp"
#include "core/logger.hpp"
#include "render/cache/ibl_cache_internal.hpp"
#include "render/ibl/cubemap_face.hpp"
#include "render/ibl/diffuse_irradiance_bake.hpp"
#include "render/ibl/specular_brdf_lut_bake.hpp"
#include "rhi/texture_transform.hpp"

#include <array>
#include <span>
#include <vector>

namespace delta::grfx::render {
    namespace {

        inline constexpr char const *kDiffuseIrradianceComputeShaderUri =
            "shader://ibl_diffuse_irradiance.comp.glsl";
        inline constexpr char const *kSpecularPrefilterComputeShaderUri = "shader://ibl_specular_prefilter.comp.glsl";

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

        [[nodiscard]] core::u32 dispatchGroupCount(core::u32 size, core::u32 local_size) noexcept {
            return (size + local_size - 1U) / local_size;
        }

    } // namespace

    bool uploadBackgroundCubemap(rhi::TextureCube &texture, LoadedSkyboxFaces const &loaded_faces) {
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

    bool uploadDiffuseIrradianceCubemap(rhi::TextureCube &texture, CpuCubemapImage const &image) {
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

    bool uploadFloatCubemap(rhi::TextureCube &texture, CpuCubemapImage const &image) {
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

    bool uploadSpecularPrefilteredCubemap(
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

    CpuSpecularPrefilteredCubemap bakeSpecularPrefilterFromSource(CpuCubemapImage const &source) {
        return bakeSpecularPrefilteredCubemap({
            .source       = &source,
            .base_size    = kDefaultSpecularPrefilterBaseSize,
            .mip_count    = kDefaultSpecularPrefilterMipCount,
            .sample_count = kDefaultSpecularPrefilterSampleCount,
        });
    }

    bool prepareSpecularBrdfLut(IblCacheState &state) {
        if (!state.fallback_brdf_lut.isValid()) {
            core::Status const fallback_lut_status = createFallbackBrdfLut(state.fallback_brdf_lut);
            if (!core::ok(fallback_lut_status)) {
                DELTA_GRFX_LOG_WARN(
                    "Failed to create fallback specular BRDF LUT: {}",
                    fallback_lut_status.error().message
                );
                return false;
            }
        }

        if (!state.specular_brdf_lut.isValid()) {
            CpuSpecularBrdfLutImage const brdf_lut = bakeSpecularBrdfLut();
            if (!uploadSpecularBrdfLut(state.specular_brdf_lut, brdf_lut)) {
                DELTA_GRFX_LOG_WARN("Failed to bake or upload specular BRDF LUT. Falling back to 1x1 LUT.");
            }
        }

        return state.specular_brdf_lut.isValid() || state.fallback_brdf_lut.isValid();
    }

    bool prepareGpuDiffuseIrradiance(IblCacheState &state, rhi::TextureCube const &source_cubemap) {
        if (state.asset_server == nullptr || !source_cubemap.isValid()) {
            return false;
        }

        if (!state.diffuse_irradiance_pipeline.isValid()) {
            asset::AssetTextLoadResult const shader_source =
                state.asset_server->loadTextAsset(kDiffuseIrradianceComputeShaderUri);
            if (!core::ok(shader_source)) {
                DELTA_GRFX_LOG_WARN(
                    "Failed to load diffuse IBL compute shader '{}': {}",
                    kDiffuseIrradianceComputeShaderUri,
                    shader_source.error().message
                );
                return false;
            }

            core::Status const pipeline_status = state.diffuse_irradiance_pipeline.create({
                .compute_source = shader_source->text.c_str(),
            });
            if (!core::ok(pipeline_status)) {
                DELTA_GRFX_LOG_WARN(
                    "Failed to create diffuse IBL compute pipeline: {}",
                    pipeline_status.error().message
                );
                return false;
            }
        }

        state.diffuse_irradiance_cubemap.destroy();
        core::Status const storage_status = state.diffuse_irradiance_cubemap.createStorage({
            .size      = static_cast<core::i32>(kDefaultDiffuseIrradianceSize),
            .format    = rhi::TextureFormat::R16G16B16A16Float,
            .mip_count = 1,
        });
        if (!core::ok(storage_status)) {
            DELTA_GRFX_LOG_WARN("Failed to allocate diffuse IBL GPU cubemap: {}", storage_status.error().message);
            return false;
        }

        source_cubemap.bindToSlot(0);
        state.diffuse_irradiance_cubemap.bindImageToSlot(0, 0, rhi::TextureImageAccess::WriteOnly);
        state.diffuse_irradiance_pipeline.setInt(
            "u_sample_size",
            static_cast<int>(kGpuDiffuseIrradianceSampleSize)
        );
        state.diffuse_irradiance_pipeline.setInt(
            "u_output_size",
            static_cast<int>(kDefaultDiffuseIrradianceSize)
        );
        state.diffuse_irradiance_pipeline.dispatch(
            dispatchGroupCount(kDefaultDiffuseIrradianceSize, 8U),
            dispatchGroupCount(kDefaultDiffuseIrradianceSize, 8U),
            6U
        );
        rhi::memoryBarrierForTextureFetch();
        return state.diffuse_irradiance_cubemap.isValid();
    }

    bool prepareGpuSpecularPrefilter(IblCacheState &state, rhi::TextureCube const &source_cubemap) {
        if (state.asset_server == nullptr || !source_cubemap.isValid()) {
            return false;
        }

        if (!state.specular_prefilter_pipeline.isValid()) {
            asset::AssetTextLoadResult const shader_source =
                state.asset_server->loadTextAsset(kSpecularPrefilterComputeShaderUri);
            if (!core::ok(shader_source)) {
                DELTA_GRFX_LOG_WARN(
                    "Failed to load specular IBL compute shader '{}': {}",
                    kSpecularPrefilterComputeShaderUri,
                    shader_source.error().message
                );
                return false;
            }

            core::Status const pipeline_status = state.specular_prefilter_pipeline.create({
                .compute_source = shader_source->text.c_str(),
            });
            if (!core::ok(pipeline_status)) {
                DELTA_GRFX_LOG_WARN(
                    "Failed to create specular IBL compute pipeline: {}",
                    pipeline_status.error().message
                );
                return false;
            }
        }

        state.specular_prefiltered_cubemap.destroy();
        core::Status const storage_status = state.specular_prefiltered_cubemap.createStorage({
            .size      = static_cast<core::i32>(kDefaultSpecularPrefilterBaseSize),
            .format    = rhi::TextureFormat::R16G16B16A16Float,
            .mip_count = kDefaultSpecularPrefilterMipCount,
        });
        if (!core::ok(storage_status)) {
            DELTA_GRFX_LOG_WARN("Failed to allocate specular IBL GPU cubemap: {}", storage_status.error().message);
            return false;
        }

        source_cubemap.bindToSlot(0);
        state.specular_prefilter_pipeline.setInt("u_mip_count", static_cast<int>(kDefaultSpecularPrefilterMipCount));
        state.specular_prefilter_pipeline.setInt(
            "u_sample_count",
            static_cast<int>(kDefaultSpecularPrefilterSampleCount)
        );
        for (core::u32 mip_index = 0; mip_index < kDefaultSpecularPrefilterMipCount; ++mip_index) {
            core::u32 const mip_size =
                static_cast<core::u32>(rhi::mipDimension(kDefaultSpecularPrefilterBaseSize, mip_index));
            state.specular_prefiltered_cubemap.bindImageToSlot(0, mip_index, rhi::TextureImageAccess::WriteOnly);
            state.specular_prefilter_pipeline.setInt("u_mip_index", static_cast<int>(mip_index));
            state.specular_prefilter_pipeline.setInt("u_mip_size", static_cast<int>(mip_size));
            state.specular_prefilter_pipeline.dispatch(
                dispatchGroupCount(mip_size, 8U),
                dispatchGroupCount(mip_size, 8U),
                6U
            );
        }
        rhi::memoryBarrierForTextureFetch();
        return state.specular_prefiltered_cubemap.isValid();
    }

} // namespace delta::grfx::render
