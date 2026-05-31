#include "camera/camera.hpp"
#include "camera/projection.hpp"
#include "engine/view_system.hpp"
#include "math/matrix/mat_ops.hpp"
#include "math/scalar/scalar.hpp"
#include "render/view/view_builder.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <variant>

#include "feature/camera/world_camera.hpp"

namespace delta::grfx::engine {
    namespace {

        TEST_CASE("view system builds main view from world camera and viewport") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            scene::EntityId const camera_entity = scene::findMainCameraEntity(world);
            camera::Camera        camera        = scene::camera(world, camera_entity);
            camera.setVerticalFovY(math::radians(75.0F));
            camera.setAspectRatio(1.0F);
            camera.setNearPlane(0.2F);
            camera.setFarPlane(500.0F);
            scene::setCamera(world, camera_entity, camera);

            render::ViewportRect const viewport{
                .x      = 4,
                .y      = 8,
                .width  = 1280,
                .height = 720,
            };

            render::ViewBuildDesc const desc       = ViewSystem{}.buildMainView(world, viewport);
            auto const                 *projection = std::get_if<camera::PerspectiveProjection>(&desc.projection);

            CHECK(projection != nullptr);
            if (projection == nullptr) {
                return;
            }
            CHECK(math::isNearlyEqual(desc.camera_to_world.toMat4(), camera.cameraToWorld().toMat4()));
            CHECK(projection->vertical_fov_y == camera.verticalFovY());
            CHECK(projection->aspect_ratio == doctest::Approx(16.0F / 9.0F));
            CHECK(projection->near_plane == camera.nearPlane());
            CHECK(projection->far_plane == camera.farPlane());
            CHECK(desc.viewport.x == viewport.x);
            CHECK(desc.viewport.y == viewport.y);
            CHECK(desc.viewport.width == viewport.width);
            CHECK(desc.viewport.height == viewport.height);
        }

        TEST_CASE("view system derives projection aspect from each viewport") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            scene::EntityId const camera_entity = scene::findMainCameraEntity(world);
            camera::Camera        camera        = scene::camera(world, camera_entity);
            camera.setAspectRatio(16.0F / 9.0F);
            scene::setCamera(world, camera_entity, camera);

            render::ViewBuildDesc const square_desc = ViewSystem{}.buildMainView(
                world,
                {
                    .x      = 0,
                    .y      = 0,
                    .width  = 512,
                    .height = 512,
                }
            );
            render::ViewBuildDesc const tall_desc = ViewSystem{}.buildMainView(
                world,
                {
                    .x      = 0,
                    .y      = 0,
                    .width  = 600,
                    .height = 900,
                }
            );
            render::ViewBuildDesc const degenerate_desc = ViewSystem{}.buildMainView(
                world,
                {
                    .x      = 0,
                    .y      = 0,
                    .width  = 0,
                    .height = 0,
                }
            );

            auto const *square_projection     = std::get_if<camera::PerspectiveProjection>(&square_desc.projection);
            auto const *tall_projection       = std::get_if<camera::PerspectiveProjection>(&tall_desc.projection);
            auto const *degenerate_projection = std::get_if<camera::PerspectiveProjection>(&degenerate_desc.projection);

            CHECK(square_projection != nullptr);
            CHECK(tall_projection != nullptr);
            CHECK(degenerate_projection != nullptr);
            if (square_projection == nullptr || tall_projection == nullptr || degenerate_projection == nullptr) {
                return;
            }
            CHECK(square_projection->aspect_ratio == doctest::Approx(1.0F));
            CHECK(tall_projection->aspect_ratio == doctest::Approx(2.0F / 3.0F));
            CHECK(degenerate_projection->aspect_ratio == doctest::Approx(1.0F));
        }

        TEST_CASE("view system preserves orthographic projection and derives viewport aspect") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            scene::EntityId const camera_entity = scene::findMainCameraEntity(world);
            camera::Camera        camera        = scene::camera(world, camera_entity);
            camera.setProjection(camera::OrthographicProjection{
                .vertical_size = 5.0F,
                .aspect_ratio  = 1.0F,
                .near_plane    = 0.25F,
                .far_plane     = 50.0F,
            });
            scene::setCamera(world, camera_entity, camera);

            render::ViewBuildDesc const desc = ViewSystem{}.buildMainView(
                world,
                {
                    .x      = 0,
                    .y      = 0,
                    .width  = 1920,
                    .height = 1080,
                }
            );
            auto const *projection = std::get_if<camera::OrthographicProjection>(&desc.projection);

            CHECK(projection != nullptr);
            if (projection == nullptr) {
                return;
            }
            CHECK(projection->vertical_size == 5.0F);
            CHECK(projection->aspect_ratio == doctest::Approx(16.0F / 9.0F));
            CHECK(projection->near_plane == 0.25F);
            CHECK(projection->far_plane == 50.0F);
        }

    } // namespace
} // namespace delta::grfx::engine
