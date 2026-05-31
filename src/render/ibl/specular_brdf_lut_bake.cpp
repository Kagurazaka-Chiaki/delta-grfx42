#include "render/ibl/specular_brdf_lut_bake.hpp"

#include "core/float16.hpp"
#include "math/scalar/scalar.hpp"

#include <cmath>

namespace delta::grfx::render {
    namespace {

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
            core::f32 const a         = roughness * roughness;
            core::f32 const phi       = math::kTwoPi * xi.x;
            core::f32 const cos_theta = std::sqrt((1.0F - xi.y) / (1.0F + (a * a - 1.0F) * xi.y));
            core::f32 const sin_theta = std::sqrt(math::maximum(1.0F - cos_theta * cos_theta, 0.0F));

            return {
                std::cos(phi) * sin_theta,
                std::sin(phi) * sin_theta,
                cos_theta,
            };
        }

        [[nodiscard]] core::f32 geometrySchlickGgx(core::f32 n_dot_v, core::f32 roughness) noexcept {
            core::f32 const a = roughness;
            core::f32 const k = (a * a) * 0.5F;
            return n_dot_v / math::maximum(n_dot_v * (1.0F - k) + k, 0.0001F);
        }

        [[nodiscard]] core::f32 geometrySmith(core::f32 n_dot_v, core::f32 n_dot_l, core::f32 roughness) noexcept {
            return geometrySchlickGgx(n_dot_v, roughness) * geometrySchlickGgx(n_dot_l, roughness);
        }

        [[nodiscard]] math::Vec2 integrateBrdf(core::f32 n_dot_v, core::f32 roughness, core::u32 sample_count) noexcept {
            n_dot_v   = math::clamp(n_dot_v, 0.0001F, 1.0F);
            roughness = math::clamp(roughness, 0.0F, 1.0F);

            math::Vec3 const view{
                std::sqrt(math::maximum(1.0F - n_dot_v * n_dot_v, 0.0F)),
                0.0F,
                n_dot_v,
            };

            core::f32 scale = 0.0F;
            core::f32 bias  = 0.0F;
            for (core::u32 sample_index = 0; sample_index < sample_count; ++sample_index) {
                math::Vec2 const xi          = hammersley(sample_index, sample_count);
                math::Vec3 const half_vector = importanceSampleGgx(xi, roughness);
                math::Vec3 const light       = math::normalized(2.0F * math::dot(view, half_vector) * half_vector - view);

                core::f32 const n_dot_l = math::maximum(light.z, 0.0F);
                core::f32 const n_dot_h = math::maximum(half_vector.z, 0.0F);
                core::f32 const v_dot_h = math::maximum(math::dot(view, half_vector), 0.0F);
                if (n_dot_l <= 0.0F || n_dot_h <= 0.0F) {
                    continue;
                }

                core::f32 const geometry = geometrySmith(n_dot_v, n_dot_l, roughness);
                core::f32 const g_vis    = geometry * v_dot_h / math::maximum(n_dot_h * n_dot_v, 0.0001F);
                core::f32 const fresnel  = std::pow(1.0F - v_dot_h, 5.0F);
                scale += (1.0F - fresnel) * g_vis;
                bias += fresnel * g_vis;
            }

            core::f32 const inv_sample_count = 1.0F / static_cast<core::f32>(sample_count);
            return {
                scale * inv_sample_count,
                bias * inv_sample_count,
            };
        }

    } // namespace

    bool CpuSpecularBrdfLutImage::isValid() const noexcept {
        return size > 0 && texels.size() == static_cast<core::usize>(size) * static_cast<core::usize>(size);
    }

    math::Vec2 CpuSpecularBrdfLutImage::texel(core::u32 x, core::u32 y) const noexcept {
        if (!isValid() || x >= size || y >= size) {
            return {};
        }
        return texels[static_cast<core::usize>(y) * size + x];
    }

    CpuSpecularBrdfLutImage bakeSpecularBrdfLut(SpecularBrdfLutBakeDesc const &desc) {
        if (desc.size == 0 || desc.sample_count == 0) {
            return {};
        }

        CpuSpecularBrdfLutImage image{};
        image.size = desc.size;
        image.texels.resize(static_cast<core::usize>(desc.size) * desc.size);

        for (core::u32 y = 0; y < desc.size; ++y) {
            core::f32 const roughness = (static_cast<core::f32>(y) + 0.5F) / static_cast<core::f32>(desc.size);
            for (core::u32 x = 0; x < desc.size; ++x) {
                core::f32 const n_dot_v = (static_cast<core::f32>(x) + 0.5F) / static_cast<core::f32>(desc.size);
                image.texels[static_cast<core::usize>(y) * desc.size + x] =
                    integrateBrdf(n_dot_v, roughness, desc.sample_count);
            }
        }

        return image;
    }

    void writeR16G16B16A16Float(std::vector<core::u16> &target, CpuSpecularBrdfLutImage const &image) {
        target.clear();
        if (!image.isValid()) {
            return;
        }

        target.resize(static_cast<core::usize>(image.size) * image.size * 4U);
        for (core::usize texel_index = 0; texel_index < image.texels.size(); ++texel_index) {
            math::Vec2 const  texel = image.texels[texel_index];
            core::usize const base  = texel_index * 4U;
            target[base + 0U]       = core::floatToHalfBits(math::maximum(texel.x, 0.0F));
            target[base + 1U]       = core::floatToHalfBits(math::maximum(texel.y, 0.0F));
            target[base + 2U]       = core::floatToHalfBits(0.0F);
            target[base + 3U]       = core::floatToHalfBits(1.0F);
        }
    }

} // namespace delta::grfx::render
