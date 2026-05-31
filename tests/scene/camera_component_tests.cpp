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
            camera::Camera const         camera{};
            scene::CameraComponent const component{};
            auto const                  *projection = std::get_if<camera::PerspectiveProjection>(&component.projection);

            CHECK(projection != nullptr);
            if (projection == nullptr) {
                return;
            }
            CHECK(projection->vertical_fov_y == camera.verticalFovY());
            CHECK(projection->aspect_ratio == camera.aspectRatio());
            CHECK(projection->near_plane == camera.nearPlane());
            CHECK(projection->far_plane == camera.farPlane());
        }

        TEST_CASE("camera data can be extracted into placeholder scene components") {
            camera::Camera camera{};
            camera.setCameraToWorld(math::SE3::fromRotationTranslation(math::SO3::identity(), math::Vec3{1.0F, 2.0F, 3.0F}));
            camera.setVerticalFovY(math::radians(70.0F));
            camera.setAspectRatio(16.0F / 9.0F);
            camera.setNearPlane(0.25F);
            camera.setFarPlane(250.0F);

            TransformComponent const     transform  = scene::transformComponentFromCamera(camera);
            scene::CameraComponent const component  = scene::cameraComponentFromCamera(camera);
            auto const                  *projection = std::get_if<camera::PerspectiveProjection>(&component.projection);

            CHECK(projection != nullptr);
            if (projection == nullptr) {
                return;
            }
            CHECK(math::isNearlyEqual(transform.rigidLocalToWorld().toMat4(), camera.cameraToWorld().toMat4()));
            CHECK(transform.scale == math::Vec3{1.0F, 1.0F, 1.0F});
            CHECK(projection->vertical_fov_y == camera.verticalFovY());
            CHECK(projection->aspect_ratio == camera.aspectRatio());
            CHECK(projection->near_plane == camera.nearPlane());
            CHECK(projection->far_plane == camera.farPlane());
        }

        TEST_CASE("camera data can be rebuilt from placeholder scene components") {
            camera::Camera camera{};
            camera.setCameraToWorld(math::SE3::fromRotationTranslation(math::SO3::identity(), math::Vec3{1.0F, 2.0F, 3.0F}));
            camera.setVerticalFovY(math::radians(70.0F));
            camera.setAspectRatio(16.0F / 9.0F);
            camera.setNearPlane(0.25F);
            camera.setFarPlane(250.0F);

            camera::Camera const rebuilt_camera = scene::cameraFromComponents(
                scene::transformComponentFromCamera(camera),
                scene::cameraComponentFromCamera(camera)
            );

            CHECK(math::isNearlyEqual(rebuilt_camera.cameraToWorld().toMat4(), camera.cameraToWorld().toMat4()));
            CHECK(rebuilt_camera.verticalFovY() == camera.verticalFovY());
            CHECK(rebuilt_camera.aspectRatio() == camera.aspectRatio());
            CHECK(rebuilt_camera.nearPlane() == camera.nearPlane());
            CHECK(rebuilt_camera.farPlane() == camera.farPlane());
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
