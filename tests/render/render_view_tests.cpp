#include "math/matrix.hpp"
#include "math/matrix/mat_ops.hpp"
#include "render/view/render_view.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::render {
    namespace {

        TEST_CASE("render view defaults to identity matrices") {
            RenderView const view{RenderViewDesc{}};

            CHECK(view.view() == math::Mat4x4::identity());
            CHECK(view.projection() == math::Mat4x4::identity());
            CHECK(view.viewProjection() == math::Mat4x4::identity());
            CHECK(view.cameraPosition() == math::Vec3{});
        }

        TEST_CASE("render view composes projection and view") {
            math::Mat4x4 view_matrix       = math::Mat4x4::identity();
            math::Mat4x4 projection_matrix = math::Mat4x4::identity();
            view_matrix(0, 3)              = -2.0F;
            projection_matrix(1, 1)        = 3.0F;
            math::Vec3 const camera_position{1.0F, 2.0F, 3.0F};

            RenderView const view{
                {
                 .view            = view_matrix,
                 .projection      = projection_matrix,
                 .camera_position = camera_position,
                 }
            };
            CHECK(math::isNearlyEqual(view.viewProjection(), view.projection() * view.view()));
            CHECK(view.cameraPosition() == camera_position);
        }

    } // namespace
} // namespace delta::grfx::render
