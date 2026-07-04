#ifndef DELTA_GRFX_RENDER_VIEW_ENVIRONMENT_UNIFORM_HPP
#define DELTA_GRFX_RENDER_VIEW_ENVIRONMENT_UNIFORM_HPP

#include "core/types.hpp"
#include "math/vector.hpp"
#include "render/core/render_environment.hpp"

#include <array>

namespace delta::grfx::render {

    inline constexpr core::usize kMaxPbrPointLights = 4U;

    // EnvironmentUniform 是 PBR 环境光的 std140 GPU 表示，颜色 rgb 和强度 a 成对打包。
    struct alignas(16) EnvironmentUniform {
        math::Vec4                                 sky_color_diffuse_intensity;
        math::Vec4                                 ground_color_specular_intensity;
        math::Vec4                                 ibl_specular_lod;
        math::Vec4                                 pbr_debug;
        std::array<math::Vec4, kMaxPbrPointLights> point_light_positions;
        std::array<math::Vec4, kMaxPbrPointLights> point_light_colors_intensities;
        math::Vec4                                 point_light_count;
    };

    [[nodiscard]] inline EnvironmentUniform environmentUniformFrom(RenderEnvironment const &environment) noexcept {
        return {
            .sky_color_diffuse_intensity = {
                                            environment.sky_color.x,
                                            environment.sky_color.y,
                                            environment.sky_color.z,
                                            environment.diffuse_intensity,
                                            },
            .ground_color_specular_intensity = {
                                            environment.ground_color.x,
                                            environment.ground_color.y,
                                            environment.ground_color.z,
                                            environment.specular_intensity,
                                            },
            .ibl_specular_lod               = {0.0F, 0.0F, 0.0F, 0.0F},
            .pbr_debug                      = {0.0F, 0.0F, 0.0F, 0.0F},
            .point_light_positions          = {},
            .point_light_colors_intensities = {},
            .point_light_count              = {0.0F, 0.0F, 0.0F, 0.0F},
        };
    }

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_VIEW_ENVIRONMENT_UNIFORM_HPP
