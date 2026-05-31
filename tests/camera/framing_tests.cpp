#include "camera/framing.hpp"
#include "camera/view.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <limits>
#include <optional>

namespace delta::grfx::camera {
    namespace {

        [[nodiscard]] math::Vec3 cameraForward(Camera const &camera) {
            return camera.cameraToWorld().transformVector(math::Vec3{0.0F, 0.0F, -1.0F});
        }

        [[nodiscard]] math::Vec3 cameraRight(Camera const &camera) {
            return camera.cameraToWorld().transformVector(math::Vec3{1.0F, 0.0F, 0.0F});
        }

        [[nodiscard]] math::Vec3 cameraUp(Camera const &camera) {
            return camera.cameraToWorld().transformVector(math::Vec3{0.0F, 1.0F, 0.0F});
        }

        [[nodiscard]] bool allCornersFitPerspective(Camera const &camera, CameraFrameBounds const &bounds) {
            math::Scalar const vertical_scale   = std::tan(camera.verticalFovY() * math::Scalar{0.5F});
            math::Scalar const horizontal_scale = vertical_scale * camera.aspectRatio();
            math::Vec3 const   right            = cameraRight(camera);
            math::Vec3 const   up               = cameraUp(camera);
            math::Vec3 const   forward          = cameraForward(camera);
            for (math::Vec3 const corner: frameBoundsCorners(bounds)) {
                math::Vec3 const   delta = corner - camera.position();
                math::Scalar const depth = math::dot(delta, forward);
                if (depth <= camera.nearPlane() || depth >= camera.farPlane()) {
                    return false;
                }
                if (std::abs(math::dot(delta, right)) > (depth * horizontal_scale) + 0.001F) {
                    return false;
                }
                if (std::abs(math::dot(delta, up)) > (depth * vertical_scale) + 0.001F) {
                    return false;
                }
            }
            return true;
        }

        TEST_CASE("camera frame distance matches viewport framing margin") {
            math::Scalar const radius = 2.0F;
            math::Scalar const fov_y  = math::kPi / 2.0F;

            std::optional<math::Scalar> const distance = cameraFrameDistance(fov_y, radius);

            CHECK(distance.has_value());
            if (!distance.has_value()) {
                return;
            }
            CHECK(math::isNearlyEqual(*distance, radius * kDefaultFrameMargin));
        }

        TEST_CASE("camera frame distance clamps zero radius to preview minimum") {
            std::optional<math::Scalar> const distance = cameraFrameDistance(math::kPi / 2.0F, 0.0F);

            CHECK(distance.has_value());
            if (!distance.has_value()) {
                return;
            }
            CHECK(math::isNearlyEqual(*distance, kMinimumFrameRadius * kDefaultFrameMargin));
        }

        TEST_CASE("camera frame distance rejects non-finite radius") {
            std::optional<math::Scalar> const distance =
                cameraFrameDistance(math::kPi / 2.0F, std::numeric_limits<math::Scalar>::infinity());

            CHECK_FALSE(distance.has_value());
        }

        TEST_CASE("camera frames sphere by looking at center from computed distance") {
            Camera camera{};
            camera.setCameraToWorld(cameraToWorldFromLookAt(
                math::Vec3{1.0F, std::sqrt(2.0F), std::sqrt(3.0F)},
                math::Vec3{},
                math::Vec3{0.0F, 0.0F, 1.0F}
            ));
            math::Vec3 const   center{4.0F, 5.0F, 6.0F};
            math::Scalar const radius = 3.0F;

            std::optional<Camera> const framed =
                frameCameraToSphere(camera, center, radius, math::Vec3{0.0F, 0.0F, 1.0F});

            CHECK(framed.has_value());
            if (!framed.has_value()) {
                return;
            }

            std::optional<math::Scalar> const expected_distance = cameraFrameDistance(camera.verticalFovY(), radius);
            CHECK(expected_distance.has_value());
            if (!expected_distance.has_value()) {
                return;
            }
            CHECK(math::isNearlyEqual(math::length(framed->position() - center), *expected_distance, 0.001F));
            CHECK(math::isNearlyEqual(cameraForward(*framed), math::normalized(center - framed->position()), 0.001F));
            CHECK(framed->nearPlane() < *expected_distance);
            CHECK(framed->farPlane() > *expected_distance + radius);
        }

        TEST_CASE("camera frames wide bounds with projected horizontal and vertical fit") {
            Camera camera{};
            camera.setAspectRatio(16.0F / 9.0F);
            camera.setCameraToWorld(cameraToWorldFromLookAt(
                math::Vec3{0.0F, -10.0F, 0.0F},
                math::Vec3{},
                math::Vec3{0.0F, 0.0F, 1.0F}
            ));
            CameraFrameBounds const bounds{
                .minimum = {-5.0F, -0.1F, -0.5F},
                .maximum = { 5.0F,  0.1F,  0.5F},
            };

            std::optional<Camera> const framed =
                frameCameraToBounds(camera, bounds, math::Vec3{0.0F, 0.0F, 1.0F});

            CHECK(framed.has_value());
            if (!framed.has_value()) {
                return;
            }

            math::Vec3 const                  center          = frameBoundsCenter(bounds);
            math::Scalar const                radius          = frameBoundsRadius(bounds, center);
            std::optional<math::Scalar> const sphere_distance = cameraFrameDistance(camera.verticalFovY(), radius);
            CHECK(sphere_distance.has_value());
            if (!sphere_distance.has_value()) {
                return;
            }

            CHECK(math::length(framed->position() - center) < *sphere_distance);
            CHECK(allCornersFitPerspective(*framed, bounds));
        }

        TEST_CASE("camera frame bounds rejects invalid aspect ratio") {
            Camera camera{};
            camera.setAspectRatio(0.0F);
            CameraFrameBounds const bounds{
                .minimum = {-1.0F, -1.0F, -1.0F},
                .maximum = { 1.0F,  1.0F,  1.0F},
            };

            std::optional<Camera> const framed =
                frameCameraToBounds(camera, bounds, math::Vec3{0.0F, 0.0F, 1.0F});

            CHECK_FALSE(framed.has_value());
        }

        TEST_CASE("camera frame bounds handles zero-size bounds with minimum preview distance") {
            Camera camera{};
            camera.setAspectRatio(16.0F / 9.0F);
            CameraFrameBounds const bounds{
                .minimum = {1.0F, 2.0F, 3.0F},
                .maximum = {1.0F, 2.0F, 3.0F},
            };

            std::optional<Camera> const framed =
                frameCameraToBounds(camera, bounds, math::Vec3{0.0F, 0.0F, 1.0F});

            CHECK(framed.has_value());
            if (!framed.has_value()) {
                return;
            }
            CHECK(math::length(framed->position() - frameBoundsCenter(bounds)) >= kMinimumFrameRadius - 0.001F);
            CHECK(framed->nearPlane() < framed->farPlane());
        }

        TEST_CASE("camera frame bounds keeps tiny nonzero assets tightly framed") {
            Camera camera{};
            camera.setAspectRatio(16.0F / 9.0F);
            camera.setCameraToWorld(cameraToWorldFromLookAt(
                math::Vec3{0.0F, -1.0F, 0.0F},
                math::Vec3{},
                math::Vec3{0.0F, 0.0F, 1.0F}
            ));
            CameraFrameBounds const bounds{
                .minimum = {-0.0035F, -0.0005F, -0.003F},
                .maximum = { 0.0065F,  0.0065F, 0.0005F},
            };

            std::optional<Camera> const framed =
                frameCameraToBounds(camera, bounds, math::Vec3{0.0F, 0.0F, 1.0F});

            CHECK(framed.has_value());
            if (!framed.has_value()) {
                return;
            }
            CHECK(math::length(framed->position() - frameBoundsCenter(bounds)) < kMinimumFrameRadius);
            CHECK(allCornersFitPerspective(*framed, bounds));
        }

    } // namespace
} // namespace delta::grfx::camera
