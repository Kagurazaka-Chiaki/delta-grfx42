#include "math/matrix.hpp"
#include "math/matrix/mat_ops.hpp"
#include "render/view/debug_view_override.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] RenderView testRenderView() {
            math::Mat4x4 view       = math::Mat4x4::identity();
            math::Mat4x4 projection = math::Mat4x4::identity();
            view(0, 3)              = 2.0F;
            projection(1, 1)        = 3.0F;
            return RenderView{
                {
                 .view            = view,
                 .projection      = projection,
                 .camera_position = {1.0F, 2.0F, 3.0F},
                 }
            };
        }

        TEST_CASE("debug view override keeps scene camera by default") {
            RenderView const source = testRenderView();

            RenderView const result = applyDebugViewOverride(
                source,
                {.width = 640, .height = 480},
                RenderDebugOptions{}
            );

            CHECK(result.view() == source.view());
            CHECK(result.projection() == source.projection());
            CHECK(result.cameraPosition() == source.cameraPosition());
        }

        TEST_CASE("debug view override applies fixed translate view") {
            RenderDebugOptions options{};
            options.view = ViewDebugMode::FixedTranslate;

            RenderView const result = applyDebugViewOverride(
                testRenderView(),
                {.width = 640, .height = 480},
                options
            );

            CHECK(result.view()(0, 3) == 0.0F);
            CHECK(result.view()(2, 3) == -4.0F);
        }

        TEST_CASE("debug view override applies identity projection") {
            RenderDebugOptions options{};
            options.projection = ProjectionDebugMode::Identity;

            RenderView const result = applyDebugViewOverride(
                testRenderView(),
                {.width = 640, .height = 480},
                options
            );

            CHECK(result.projection() == math::Mat4x4::identity());
        }

        TEST_CASE("debug view override builds orthographic projection from viewport aspect") {
            RenderDebugOptions options{};
            options.projection = ProjectionDebugMode::Orthographic;

            RenderView const result = applyDebugViewOverride(
                testRenderView(),
                {.width = 800, .height = 400},
                options
            );

            CHECK(result.projection()(0, 0) == doctest::Approx(0.25F));
            CHECK(result.projection()(1, 1) == doctest::Approx(0.5F));
        }

    } // namespace
} // namespace delta::grfx::render
