#include "render/ibl/specular_prefilter_bake.hpp"

#include "core/float16.hpp"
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

        [[nodiscard]] core::u32 clampedMipCount(core::u32 base_size, core::u32 requested_mip_count) noexcept {
            if (base_size == 0U || requested_mip_count == 0U) {
                return 0U;
            }

            core::u32 size     = base_size;
            core::u32 max_mips = 1U;
            while (size > 1U) {
                size /= 2U;
                ++max_mips;
            }
            return std::min(requested_mip_count, max_mips);
        }

        [[nodiscard]] core::u32 mipSize(core::u32 base_size, core::u32 mip_index) noexcept {
            core::u32 size = base_size;
            for (core::u32 index = 0; index < mip_index; ++index) {
                size = size > 1U ? size / 2U : 1U;
            }
            return size;
        }

        void resizeMip(CpuSpecularPrefilterMip &mip, core::u32 size) {
            mip.size                      = size;
            std::size_t const texel_count = static_cast<std::size_t>(size) * static_cast<std::size_t>(size);
            for (std::vector<math::Vec3> &face: mip.faces) {
                face.assign(texel_count, {});
            }
        }

        [[nodiscard]] core::f32 radicalInverseVdc(core::u32 bits) noexcept {
            bits = (bits << 16U) | (bits >> 16U);
            bits = ((bits & 0x55555555U) << 1U) | ((bits & 0xAAAAAAAAU) >> 1U);
            bits = ((bits & 0x33333333U) << 2U) | ((bits & 0xCCCCCCCCU) >> 2U);
            bits = ((bits & 0x0F0F0F0FU) << 4U) | ((bits & 0xF0F0F0F0U) >> 4U);
            bits = ((bits & 0x00FF00FFU) << 8U) | ((bits & 0xFF00FF00U) >> 8U);
            return static_cast<core::f32>(bits) * 2.3283064365386963e-10F;
        }

        [[nodiscard]] math::Vec2 hammersley(core::u32 index, core::u32 sample_count) noexcept {
            return {
                static_cast<core::f32>(index) / static_cast<core::f32>(sample_count),
                radicalInverseVdc(index),
            };
        }

        [[nodiscard]] math::Vec3 importanceSampleGgx(math::Vec2 xi, core::f32 roughness) noexcept {
            core::f32 const alpha     = roughness * roughness;
            core::f32 const alpha2    = alpha * alpha;
            core::f32 const phi       = math::kTwoPi * xi.x;
            core::f32 const cos_theta = std::sqrt((1.0F - xi.y) / (1.0F + (alpha2 - 1.0F) * xi.y));
            core::f32 const sin_theta = std::sqrt(math::maximum(1.0F - cos_theta * cos_theta, 0.0F));

            return {
                std::cos(phi) * sin_theta,
                std::sin(phi) * sin_theta,
                cos_theta,
            };
        }

        [[nodiscard]] math::Vec3 tangentToWorld(math::Vec3 tangent_space, math::Vec3 normal) noexcept {
            math::Vec3 const up =
                math::abs(normal.z) < 0.999F ? math::Vec3{0.0F, 0.0F, 1.0F} : math::Vec3{1.0F, 0.0F, 0.0F};
            math::Vec3 const tangent   = math::normalized(math::cross(up, normal));
            math::Vec3 const bitangent = math::cross(normal, tangent);
            return math::normalized(tangent * tangent_space.x + bitangent * tangent_space.y + normal * tangent_space.z);
        }

        [[nodiscard]] math::Vec3 prefilterDirection(
            CpuCubemapImage const &source,
            math::Vec3             reflection_direction,
            core::f32              roughness,
            core::u32              sample_count
        ) noexcept {
            reflection_direction = math::normalized(reflection_direction);
            if (roughness <= 0.0001F) {
                return source.sampleDirection(reflection_direction);
            }

            math::Vec3 prefiltered_color{};
            core::f32  total_weight = 0.0F;
            for (core::u32 sample_index = 0; sample_index < sample_count; ++sample_index) {
                math::Vec2 const xi          = hammersley(sample_index, sample_count);
                math::Vec3 const half_vector = tangentToWorld(importanceSampleGgx(xi, roughness), reflection_direction);
                math::Vec3 const light_dir   = math::normalized(2.0F * math::dot(reflection_direction, half_vector) * half_vector - reflection_direction);
                core::f32 const  n_dot_l     = math::maximum(math::dot(reflection_direction, light_dir), 0.0F);
                if (n_dot_l <= 0.0F) {
                    continue;
                }

                prefiltered_color += source.sampleDirection(light_dir) * n_dot_l;
                total_weight += n_dot_l;
            }

            return total_weight > 0.0F ? prefiltered_color / total_weight : source.sampleDirection(reflection_direction);
        }

    } // namespace

    bool CpuSpecularPrefilterMip::isValid() const noexcept {
        if (size == 0U) {
            return false;
        }

        std::size_t const expected_texel_count = static_cast<std::size_t>(size) * static_cast<std::size_t>(size);
        return std::ranges::all_of(faces, [expected_texel_count](std::vector<math::Vec3> const &face) {
            return face.size() == expected_texel_count;
        });
    }

    math::Vec3 CpuSpecularPrefilterMip::texel(CubemapFace face, core::u32 x, core::u32 y) const noexcept {
        if (!isValid() || x >= size || y >= size) {
            return {};
        }
        return faces[cubemapFaceIndex(face)][texelIndex(x, y, size)];
    }

    bool CpuSpecularPrefilteredCubemap::isValid() const noexcept {
        if (base_size == 0U || mips.empty() || mips.front().size != base_size) {
            return false;
        }
        return std::ranges::all_of(mips, [](CpuSpecularPrefilterMip const &mip) {
            return mip.isValid();
        });
    }

    core::u32 CpuSpecularPrefilteredCubemap::mipCount() const noexcept {
        return static_cast<core::u32>(mips.size());
    }

    CpuSpecularPrefilteredCubemap bakeSpecularPrefilteredCubemap(SpecularPrefilterBakeDesc const &desc) {
        if (desc.source == nullptr || !desc.source->isValid() || desc.base_size == 0U || desc.mip_count == 0U ||
            desc.sample_count == 0U) {
            return {};
        }

        CpuSpecularPrefilteredCubemap result{};
        result.base_size          = desc.base_size;
        core::u32 const mip_count = clampedMipCount(desc.base_size, desc.mip_count);
        result.mips.resize(mip_count);

        for (core::u32 mip_index = 0; mip_index < mip_count; ++mip_index) {
            core::u32 const size = mipSize(desc.base_size, mip_index);
            resizeMip(result.mips[mip_index], size);

            core::f32 const roughness =
                mip_count > 1U ? static_cast<core::f32>(mip_index) / static_cast<core::f32>(mip_count - 1U) : 0.0F;
            for (core::u32 face_index = 0; face_index < kCubemapFaceCount; ++face_index) {
                CubemapFace const face = cubemapFaceFromIndex(face_index);
                for (core::u32 y = 0; y < size; ++y) {
                    for (core::u32 x = 0; x < size; ++x) {
                        math::Vec3 const reflection_direction = cubemapTexelDirection(face, x, y, size);
                        result.mips[mip_index].faces[face_index][texelIndex(x, y, size)] =
                            prefilterDirection(*desc.source, reflection_direction, roughness, desc.sample_count);
                    }
                }
            }
        }

        return result;
    }

    void writeR16G16B16A16Float(
        std::vector<core::u16>              &target,
        CpuSpecularPrefilteredCubemap const &image,
        core::u32                            mip_index,
        core::u32                            face_index
    ) {
        target.clear();
        if (!image.isValid() || mip_index >= image.mipCount() || face_index >= kCubemapFaceCount) {
            return;
        }

        CpuSpecularPrefilterMip const &mip = image.mips[mip_index];
        target.resize(static_cast<core::usize>(mip.size) * static_cast<core::usize>(mip.size) * 4U);
        for (core::u32 y = 0; y < mip.size; ++y) {
            for (core::u32 x = 0; x < mip.size; ++x) {
                math::Vec3 const  color = mip.faces[face_index][texelIndex(x, y, mip.size)];
                core::usize const base  = (static_cast<core::usize>(y) * mip.size + x) * 4U;
                target[base + 0U]       = core::floatToHalfBits(math::maximum(color.x, 0.0F));
                target[base + 1U]       = core::floatToHalfBits(math::maximum(color.y, 0.0F));
                target[base + 2U]       = core::floatToHalfBits(math::maximum(color.z, 0.0F));
                target[base + 3U]       = core::floatToHalfBits(1.0F);
            }
        }
    }

} // namespace delta::grfx::render
