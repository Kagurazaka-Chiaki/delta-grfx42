#include "camera/camera.hpp"
#include "camera/projection.hpp"
#include "math/lie/se3.hpp"
#include "math/lie/so3.hpp"
#include "math/matrix.hpp"
#include "math/vector.hpp"
#include "scene/component/transform/component.hpp"

#include <doctest/doctest.h>

#include <variant>

#include "feature/camera/component.hpp"

namespace delta::grfx::scene {
    namespace {

        TEST_CASE("scene transform component defaults to identity") {
            TransformComponent const transform{};

            CHECK(transform.translation == math::Vec3{0.0F, 0.0F, 0.0F});
            CHECK(transform.rotation == math::SO3::identity());
            CHECK(transform.scale == math::Vec3{1.0F, 1.0F, 1.0F});
            CHECK(transform.localToWorldMatrix() == math::Mat4x4::identity());
        }

        TEST_CASE("camera component defaults to perspective projection") {
            scene::CameraComponent const component{};
            auto const                  *projection = std::get_if<camera::PerspectiveProjection>(&component.projection);

            CHECK(projection != nullptr);
            if (projection == nullptr) {
                return;
            }
            CHECK(projection->vertical_fov_y == camera::PerspectiveProjection{}.vertical_fov_y);
            CHECK(projection->aspect_ratio == camera::PerspectiveProjection{}.aspect_ratio);
            CHECK(projection->near_plane == camera::PerspectiveProjection{}.near_plane);
            CHECK(projection->far_plane == camera::PerspectiveProjection{}.far_plane);
        }

        TEST_CASE("camera data can be extracted into placeholder scene components") {
            camera::Camera camera{};
            camera.setCameraToWorld(math::SE3::fromRotationTranslation(math::SO3::identity(), math::Vec3{1.0F, 2.0F, 3.0F}));
            camera.setProjection(camera::PerspectiveProjection{
                .vertical_fov_y = math::radians(70.0F),
                .aspect_ratio   = 16.0F / 9.0F,
                .near_plane     = 0.25F,
                .far_plane      = 250.0F,
            });

            TransformComponent const     transform  = scene::transformComponentFromCamera(camera);
            scene::CameraComponent const component  = scene::cameraComponentFromCamera(camera);
            auto const                  *projection = std::get_if<camera::PerspectiveProjection>(&component.projection);

            CHECK(projection != nullptr);
            if (projection == nullptr) {
                return;
            }
            CHECK(math::isNearlyEqual(transform.rigidLocalToWorld().toMat4(), camera.cameraToWorld().toMat4()));
            CHECK(transform.scale == math::Vec3{1.0F, 1.0F, 1.0F});
            auto const *camera_projection = std::get_if<camera::PerspectiveProjection>(&camera.projection());
            CHECK(camera_projection != nullptr);
            if (camera_projection == nullptr) {
                return;
            }
            CHECK(projection->vertical_fov_y == camera_projection->vertical_fov_y);
            CHECK(projection->aspect_ratio == camera_projection->aspect_ratio);
            CHECK(projection->near_plane == camera_projection->near_plane);
            CHECK(projection->far_plane == camera_projection->far_plane);
        }

        TEST_CASE("camera data can be rebuilt from placeholder scene components") {
            camera::Camera camera{};
            camera.setCameraToWorld(math::SE3::fromRotationTranslation(math::SO3::identity(), math::Vec3{1.0F, 2.0F, 3.0F}));
            camera.setProjection(camera::PerspectiveProjection{
                .vertical_fov_y = math::radians(70.0F),
                .aspect_ratio   = 16.0F / 9.0F,
                .near_plane     = 0.25F,
                .far_plane      = 250.0F,
            });

            camera::Camera const rebuilt_camera = scene::cameraFromComponents(
                scene::transformComponentFromCamera(camera),
                scene::cameraComponentFromCamera(camera)
            );

            CHECK(math::isNearlyEqual(rebuilt_camera.cameraToWorld().toMat4(), camera.cameraToWorld().toMat4()));
            CHECK(camera::projectionsNearlyEqual(rebuilt_camera.projection(), camera.projection()));
        }

        TEST_CASE("camera component roundtrip preserves orthographic projection") {
            camera::Camera camera{};
            camera.setProjection(camera::OrthographicProjection{
                .vertical_size = 6.0F,
                .aspect_ratio  = 1.25F,
                .near_plane    = 0.5F,
                .far_plane     = 60.0F,
            });

            camera::Camera const rebuilt_camera = scene::cameraFromComponents(
                scene::transformComponentFromCamera(camera),
                scene::cameraComponentFromCamera(camera)
            );

            CHECK(camera::projectionsNearlyEqual(rebuilt_camera.projection(), camera.projection()));
        }

    } // namespace
} // namespace delta::grfx::scene
