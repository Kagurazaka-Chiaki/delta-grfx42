#include "render/ibl/equirectangular_cubemap.hpp"

#include "asset/texture/hdr_texture_loader.hpp"
#include "core/types.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector/vec_ops.hpp"
#include "render/ibl/cubemap_math.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] std::size_t texelIndex(core::u32 x, core::u32 y, core::u32 size) noexcept {
            return static_cast<std::size_t>(y) * static_cast<std::size_t>(size) + static_cast<std::size_t>(x);
        }

        [[nodiscard]] math::Vec3 sampleEquirectangular(
            asset::texture::HdrTextureAsset const &source,
            math::Vec3                             direction
        ) noexcept {
            if (!source.isValid() || math::isNearlyZero(direction)) {
                return {};
            }

            direction         = math::normalized(direction);
            core::f32 const u = std::atan2(direction.z, direction.x) / math::kTwoPi + 0.5F;
            core::f32 const v = std::acos(math::clamp(direction.y, -1.0F, 1.0F)) / math::kPi;

            core::f32 const x = u * static_cast<core::f32>(source.width) - 0.5F;
            core::f32 const y = v * static_cast<core::f32>(source.height) - 0.5F;

            core::i32 const x0 = static_cast<core::i32>(std::floor(x));
            core::i32 const y0 = static_cast<core::i32>(std::floor(y));
            core::i32 const x1 = x0 + 1;
            core::i32 const y1 = y0 + 1;

            auto wrap_x = [&source](core::i32 value) noexcept -> core::u32 {
                core::i32 const width = source.width;
                core::i32       x     = value % width;
                if (x < 0) {
                    x += width;
                }
                return static_cast<core::u32>(x);
            };
            auto clamp_y = [&source](core::i32 value) noexcept -> core::u32 {
                if (value <= 0) {
                    return 0U;
                }
                core::u32 const unsigned_value = static_cast<core::u32>(value);
                core::u32 const height         = static_cast<core::u32>(source.height);
                return unsigned_value >= height ? height - 1U : unsigned_value;
            };
            auto texel = [&source](core::u32 px, core::u32 py) noexcept -> math::Vec3 {
                return source.pixels[static_cast<std::size_t>(py) * static_cast<std::size_t>(source.width) + px];
            };

            core::f32 const tx = math::clamp(x - static_cast<core::f32>(x0), 0.0F, 1.0F);
            core::f32 const ty = math::clamp(y - static_cast<core::f32>(y0), 0.0F, 1.0F);

            math::Vec3 const c00 = texel(wrap_x(x0), clamp_y(y0));
            math::Vec3 const c10 = texel(wrap_x(x1), clamp_y(y0));
            math::Vec3 const c01 = texel(wrap_x(x0), clamp_y(y1));
            math::Vec3 const c11 = texel(wrap_x(x1), clamp_y(y1));

            math::Vec3 const cx0 = c00 * (1.0F - tx) + c10 * tx;
            math::Vec3 const cx1 = c01 * (1.0F - tx) + c11 * tx;
            return cx0 * (1.0F - ty) + cx1 * ty;
        }

    } // namespace

    CpuCubemapImage bakeEquirectangularHdrToCubemap(EquirectangularCubemapBakeDesc const &desc) {
        CpuCubemapImage image;
        if (desc.source == nullptr || !desc.source->isValid() || desc.size == 0U) {
            return image;
        }

        image.size                    = desc.size;
        std::size_t const texel_count = static_cast<std::size_t>(desc.size) * static_cast<std::size_t>(desc.size);
        for (std::vector<math::Vec3> &face: image.faces) {
            face.assign(texel_count, {});
        }

        for (core::u32 face_index = 0; face_index < kCubemapFaceCount; ++face_index) {
            CubemapFace const face = cubemapFaceFromIndex(face_index);
            for (core::u32 y = 0; y < desc.size; ++y) {
                for (core::u32 x = 0; x < desc.size; ++x) {
                    math::Vec3 const direction = cubemapTexelDirection(face, x, y, desc.size);
                    image.faces[face_index][texelIndex(x, y, desc.size)] =
                        sampleEquirectangular(*desc.source, direction);
                }
            }
        }

        return image;
    }

} // namespace delta::grfx::render
