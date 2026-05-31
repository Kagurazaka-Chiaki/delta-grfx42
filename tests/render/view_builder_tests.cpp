#include "camera/projection.hpp"
#include "math/lie/se3.hpp"
#include "math/lie/so3.hpp"
#include "math/matrix.hpp"
#include "math/matrix/mat_ops.hpp"
#include "math/vector.hpp"
#include "render/view/render_view.hpp"
#include "render/view/view_builder.hpp"

#include <doctest/doctest.h>

#include <cmath>

#include "coordinate/ndc.hpp"

namespace delta::grfx::render {
    namespace {

        TEST_CASE("view builder uses inverse camera transform") {
            ViewBuilder const builder;

            RenderView const identity_view = builder.build(ViewBuildDesc{});
            CHECK(identity_view.view() == math::Mat4x4::identity());

            ViewBuildDesc desc{};
            desc.camera_to_world = math::SE3::fromRotationTranslation(
                math::SO3::fromAxisAngle(math::Vec3{0.0F, 0.0F, 1.0F}, math::kHalfPi),
                math::Vec3{1.0F, 2.0F, 3.0F}
            );

            RenderView const view = builder.build(desc);
            CHECK(math::isNearlyEqual(view.view(), desc.camera_to_world.inverse().toMat4()));
            CHECK(view.cameraPosition() == desc.camera_to_world.translation());
        }

        TEST_CASE("view builder projection uses current OpenGL perspective convention") {
            ViewBuildDesc desc{};
            desc.projection = camera::PerspectiveProjection{
                .vertical_fov_y = math::radians(60.0F),
                .aspect_ratio   = 16.0F / 9.0F,
                .near_plane     = 0.1F,
                .far_plane      = 100.0F,
            };
            auto const &perspective = std::get<camera::PerspectiveProjection>(desc.projection);

            math::Mat4x4 const projection = ViewBuilder{}.build(desc).projection();

            math::Scalar const f = math::Scalar{1} / std::tan(perspective.vertical_fov_y * math::Scalar{0.5});

            CHECK(projection(0, 0) == doctest::Approx(f / perspective.aspect_ratio));
            CHECK(projection(1, 1) == doctest::Approx(f));
            CHECK(projection(2, 2) == doctest::Approx(-(perspective.far_plane + perspective.near_plane) / (perspective.far_plane - perspective.near_plane)));
            CHECK(projection(2, 3) == doctest::Approx(-(math::Scalar{2} * perspective.far_plane * perspective.near_plane) / (perspective.far_plane - perspective.near_plane)));
            CHECK(projection(3, 2) == -1.0F);
            CHECK(projection(3, 3) == 0.0F);
        }

        TEST_CASE("view builder projection supports Vulkan perspective convention placeholder") {
            camera::PerspectiveProjection const perspective{
                .vertical_fov_y = math::radians(60.0F),
                .aspect_ratio   = 16.0F / 9.0F,
                .near_plane     = 0.1F,
                .far_plane      = 100.0F,
            };

            math::Mat4x4 const projection = projectionMatrix<coordinate::VulkanNdc>(perspective);
            math::Scalar const f          = math::Scalar{1} / std::tan(perspective.vertical_fov_y * math::Scalar{0.5});

            CHECK(projection(0, 0) == doctest::Approx(f / perspective.aspect_ratio));
            CHECK(projection(1, 1) == doctest::Approx(-f));
            CHECK(projection(2, 2) == doctest::Approx(-perspective.far_plane / (perspective.far_plane - perspective.near_plane)));
            CHECK(projection(2, 3) == doctest::Approx(-(perspective.far_plane * perspective.near_plane) / (perspective.far_plane - perspective.near_plane)));
            CHECK(projection(3, 2) == -1.0F);
            CHECK(projection(3, 3) == 0.0F);
        }

        TEST_CASE("view builder projection supports OpenGL orthographic convention") {
            ViewBuildDesc desc{};
            desc.projection = camera::OrthographicProjection{
                .vertical_size = 4.0F,
                .aspect_ratio  = 1.5F,
                .near_plane    = 0.5F,
                .far_plane     = 10.5F,
            };
            auto const &orthographic = std::get<camera::OrthographicProjection>(desc.projection);

            math::Mat4x4 const projection  = ViewBuilder{}.build(desc).projection();
            math::Scalar const half_height = orthographic.vertical_size * math::Scalar{0.5};
            math::Scalar const half_width  = half_height * orthographic.aspect_ratio;

            CHECK(projection(0, 0) == doctest::Approx(math::Scalar{1} / half_width));
            CHECK(projection(1, 1) == doctest::Approx(math::Scalar{1} / half_height));
            CHECK(projection(2, 2) == doctest::Approx(-math::Scalar{2} / (orthographic.far_plane - orthographic.near_plane)));
            CHECK(projection(2, 3) == doctest::Approx(-(orthographic.far_plane + orthographic.near_plane) / (orthographic.far_plane - orthographic.near_plane)));
            CHECK(projection(3, 2) == 0.0F);
            CHECK(projection(3, 3) == 1.0F);
        }

        TEST_CASE("view builder projection supports Vulkan orthographic convention placeholder") {
            camera::OrthographicProjection const orthographic{
                .vertical_size = 4.0F,
                .aspect_ratio  = 1.5F,
                .near_plane    = 0.5F,
                .far_plane     = 10.5F,
            };

            math::Mat4x4 const projection  = projectionMatrix<coordinate::VulkanNdc>(orthographic);
            math::Scalar const half_height = orthographic.vertical_size * math::Scalar{0.5};
            math::Scalar const half_width  = half_height * orthographic.aspect_ratio;

            CHECK(projection(0, 0) == doctest::Approx(math::Scalar{1} / half_width));
            CHECK(projection(1, 1) == doctest::Approx(-math::Scalar{1} / half_height));
            CHECK(projection(2, 2) == doctest::Approx(-math::Scalar{1} / (orthographic.far_plane - orthographic.near_plane)));
            CHECK(projection(2, 3) == doctest::Approx(-orthographic.near_plane / (orthographic.far_plane - orthographic.near_plane)));
            CHECK(projection(3, 2) == 0.0F);
            CHECK(projection(3, 3) == 1.0F);
        }

        TEST_CASE("view builder composes render view matrices") {
            ViewBuildDesc desc{};
            desc.camera_to_world = math::SE3::fromRotationTranslation(math::SO3::identity(), math::Vec3{0.0F, 0.0F, 2.4F});
            desc.projection      = camera::PerspectiveProjection{
                .vertical_fov_y = math::kHalfPi,
                .aspect_ratio   = 4.0F / 3.0F,
            };

            RenderView const view = ViewBuilder{}.build(desc);
            CHECK(math::isNearlyEqual(view.viewProjection(), view.projection() * view.view()));
        }

    } // namespace
} // namespace delta::grfx::render
