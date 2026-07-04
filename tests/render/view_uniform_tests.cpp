#include "math/matrix.hpp"
#include "render/view/environment_uniform.hpp"
#include "render/view/render_view.hpp"
#include "render/view/view_uniform.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::render {
    namespace {

        TEST_CASE("view uniform has std140 compatible matrix layout size") {
            CHECK(sizeof(ViewUniform) == 3U * 64U + 16U);
            CHECK(alignof(ViewUniform) >= 16U);
        }

        TEST_CASE("view uniform copies render view matrices") {
            math::Mat4x4 view_matrix       = math::Mat4x4::identity();
            math::Mat4x4 projection_matrix = math::Mat4x4::identity();
            view_matrix(0, 3)              = -2.0F;
            view_matrix(1, 3)              = 3.0F;
            projection_matrix(0, 0)        = 2.0F;
            projection_matrix(1, 1)        = 4.0F;
            math::Vec3 const camera_position{1.0F, 2.0F, 3.0F};

            RenderView const view{
                {
                 .view            = view_matrix,
                 .projection      = projection_matrix,
                 .camera_position = camera_position,
                 }
            };

            ViewUniform const uniform = viewUniformFrom(view);

            CHECK(uniform.view == view.view());
            CHECK(uniform.projection == view.projection());
            CHECK(uniform.view_projection == view.viewProjection());
            CHECK(uniform.camera_position == math::Vec4{camera_position.x, camera_position.y, camera_position.z, 1.0F});
        }

        TEST_CASE("environment uniform packs sky and ground colors with intensities") {
            RenderEnvironment const environment{
                .sky_color          = {0.2F,  0.4F,  0.8F},
                .ground_color       = {0.1F, 0.08F, 0.06F},
                .diffuse_intensity  = 0.5F,
                .specular_intensity = 0.25F,
            };

            EnvironmentUniform const uniform = environmentUniformFrom(environment);

            CHECK(sizeof(EnvironmentUniform) == (4U + kMaxPbrPointLights * 2U + 1U) * 16U);
            CHECK(alignof(EnvironmentUniform) >= 16U);
            CHECK(uniform.sky_color_diffuse_intensity == math::Vec4{0.2F, 0.4F, 0.8F, 0.5F});
            CHECK(uniform.ground_color_specular_intensity == math::Vec4{0.1F, 0.08F, 0.06F, 0.25F});
            CHECK(uniform.ibl_specular_lod == math::Vec4{0.0F, 0.0F, 0.0F, 0.0F});
            CHECK(uniform.pbr_debug == math::Vec4{0.0F, 0.0F, 0.0F, 0.0F});
            CHECK(uniform.point_light_count == math::Vec4{0.0F, 0.0F, 0.0F, 0.0F});
        }

    } // namespace
} // namespace delta::grfx::render
