#include "render/ibl/cubemap_pixels.hpp"

#include "core/float16.hpp"
#include "core/types.hpp"
#include "math/scalar/scalar.hpp"
#include "rhi/texture_transform.hpp"

#include <algorithm>

#include "color/packed.hpp"

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] math::Vec3 srgba8PixelToLinearVec3(core::u8 const *pixel) noexcept {
            color::LinearRgba const linear = color::srgba8ToLinear(
                color::Srgba8{
                    .r = pixel[0],
                    .g = pixel[1],
                    .b = pixel[2],
                    .a = pixel[3],
                }
            );
            return {linear.r, linear.g, linear.b};
        }

    } // namespace

    void writeR16G16B16A16Float(std::vector<core::u16> &target, CpuCubemapImage const &image, core::u32 face_index) {
        target.resize(static_cast<core::usize>(image.size) * static_cast<core::usize>(image.size) * 4U);
        for (core::u32 y = 0; y < image.size; ++y) {
            for (core::u32 x = 0; x < image.size; ++x) {
                math::Vec3 const  color = image.faces[face_index][static_cast<core::usize>(y) * image.size + x];
                core::usize const base  = (static_cast<core::usize>(y) * image.size + x) * 4U;
                target[base + 0U]       = core::floatToHalfBits(math::maximum(color[0], 0.0F));
                target[base + 1U]       = core::floatToHalfBits(math::maximum(color[1], 0.0F));
                target[base + 2U]       = core::floatToHalfBits(math::maximum(color[2], 0.0F));
                target[base + 3U]       = core::floatToHalfBits(1.0F);
            }
        }
    }

    CpuCubemapImage makeLinearCpuCubemap(LoadedSkyboxFaces const &loaded_faces, core::u32 max_size) {
        CpuCubemapImage source;
        source.size = std::min(static_cast<core::u32>(loaded_faces.extent.width), max_size);
        if (source.size == 0U) {
            return {};
        }

        core::usize const texel_count = static_cast<core::usize>(source.size) * static_cast<core::usize>(source.size);
        for (std::vector<math::Vec3> &face: source.faces) {
            face.assign(texel_count, {});
        }

        for (core::usize face_index = 0; face_index < loaded_faces.faces.size(); ++face_index) {
            asset::texture::TextureAsset const &face = loaded_faces.faces[face_index];
            rhi::TextureUploadPixels const      upload_pixels =
                rhi::transformedTextureUploadPixels(face.pixels.data(), face.width, face.height, skyboxFaceTransform(face_index));
            auto const     *pixels        = static_cast<core::u8 const *>(upload_pixels.data());
            core::u32 const upload_width  = static_cast<core::u32>(upload_pixels.width);
            core::u32 const upload_height = static_cast<core::u32>(upload_pixels.height);
            for (core::u32 y = 0; y < source.size; ++y) {
                for (core::u32 x = 0; x < source.size; ++x) {
                    core::u32 const source_x = std::min(
                        static_cast<core::u32>((static_cast<core::u64>(x) * upload_width) / source.size),
                        upload_width - 1U
                    );
                    core::u32 const source_y = std::min(
                        static_cast<core::u32>((static_cast<core::u64>(y) * upload_height) / source.size),
                        upload_height - 1U
                    );
                    core::usize const source_base =
                        (static_cast<core::usize>(source_y) * upload_width + source_x) * 4U;
                    source.faces[face_index][static_cast<core::usize>(y) * source.size + x] =
                        srgba8PixelToLinearVec3(pixels + source_base);
                }
            }
        }

        return source;
    }

    CpuCubemapImage makeIrradianceSourceCubemap(LoadedSkyboxFaces const &loaded_faces, core::u32 max_size) {
        return makeLinearCpuCubemap(loaded_faces, max_size);
    }

} // namespace delta::grfx::render
