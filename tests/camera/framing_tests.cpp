#include "camera/framing.hpp"
#include "camera/projection_policy.hpp"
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

        [[nodiscard]] constexpr math::Vec3 testWorldUp() noexcept {
            return {0.0F, 0.0F, 1.0F};
        }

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
            std::optional<math::Scalar> const vertical_fov_y =
                ProjectionPolicyView{camera.projection()}.perspectiveVerticalFovY();
            CHECK(vertical_fov_y.has_value());
            if (!vertical_fov_y.has_value()) {
                return false;
            }
            math::Scalar const vertical_scale   = std::tan(*vertical_fov_y * math::Scalar{0.5F});
            math::Scalar const horizontal_scale = vertical_scale * aspectRatio(camera.projection());
            math::Vec3 const   right            = cameraRight(camera);
            math::Vec3 const   up               = cameraUp(camera);
            math::Vec3 const   forward          = cameraForward(camera);
            for (math::Vec3 const corner: frameBoundsCorners(bounds)) {
                math::Vec3 const   delta = corner - camera.position();
                math::Scalar const depth = math::dot(delta, forward);
                if (depth <= nearPlane(camera.projection()) || depth >= farPlane(camera.projection())) {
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
                testWorldUp()
            ));
            math::Vec3 const   center{4.0F, 5.0F, 6.0F};
            math::Scalar const radius = 3.0F;

            std::optional<Camera> const framed = frameCameraToSphere(camera, center, radius, testWorldUp());

            CHECK(framed.has_value());
            if (!framed.has_value()) {
                return;
            }

            std::optional<math::Scalar> const vertical_fov_y =
                ProjectionPolicyView{camera.projection()}.perspectiveVerticalFovY();
            CHECK(vertical_fov_y.has_value());
            if (!vertical_fov_y.has_value()) {
                return;
            }
            std::optional<math::Scalar> const expected_distance = cameraFrameDistance(*vertical_fov_y, radius);
            CHECK(expected_distance.has_value());
            if (!expected_distance.has_value()) {
                return;
            }
            CHECK(math::isNearlyEqual(math::length(framed->position() - center), *expected_distance, 0.001F));
            CHECK(math::isNearlyEqual(cameraForward(*framed), math::normalized(center - framed->position()), 0.001F));
            CHECK(nearPlane(framed->projection()) < *expected_distance);
            CHECK(farPlane(framed->projection()) > *expected_distance + radius);
        }

        TEST_CASE("camera frames wide bounds with projected horizontal and vertical fit") {
            Camera     camera{};
            Projection projection = camera.projection();
            setAspectRatio(projection, 16.0F / 9.0F);
            camera.setProjection(projection);
            camera.setCameraToWorld(cameraToWorldFromLookAt(
                math::Vec3{0.0F, -10.0F, 0.0F},
                math::Vec3{},
                testWorldUp()
            ));
            CameraFrameBounds const bounds{
                .minimum = {-5.0F, -0.1F, -0.5F},
                .maximum = { 5.0F,  0.1F,  0.5F},
            };

            std::optional<Camera> const framed = frameCameraToBounds(camera, bounds, testWorldUp());

            CHECK(framed.has_value());
            if (!framed.has_value()) {
                return;
            }

            math::Vec3 const                  center = frameBoundsCenter(bounds);
            math::Scalar const                radius = frameBoundsRadius(bounds, center);
            std::optional<math::Scalar> const vertical_fov_y =
                ProjectionPolicyView{camera.projection()}.perspectiveVerticalFovY();
            CHECK(vertical_fov_y.has_value());
            if (!vertical_fov_y.has_value()) {
                return;
            }
            std::optional<math::Scalar> const sphere_distance = cameraFrameDistance(*vertical_fov_y, radius);
            CHECK(sphere_distance.has_value());
            if (!sphere_distance.has_value()) {
                return;
            }

            CHECK(math::length(framed->position() - center) < *sphere_distance);
            CHECK(allCornersFitPerspective(*framed, bounds));
        }

        TEST_CASE("camera frame bounds rejects invalid aspect ratio") {
            Camera     camera{};
            Projection projection = camera.projection();
            setAspectRatio(projection, 0.0F);
            camera.setProjection(projection);
            CameraFrameBounds const bounds{
                .minimum = {-1.0F, -1.0F, -1.0F},
                .maximum = { 1.0F,  1.0F,  1.0F},
            };

            std::optional<Camera> const framed = frameCameraToBounds(camera, bounds, testWorldUp());

            CHECK_FALSE(framed.has_value());
        }

        TEST_CASE("camera frame bounds handles zero-size bounds with minimum preview distance") {
            Camera     camera{};
            Projection projection = camera.projection();
            setAspectRatio(projection, 16.0F / 9.0F);
            camera.setProjection(projection);
            CameraFrameBounds const bounds{
                .minimum = {1.0F, 2.0F, 3.0F},
                .maximum = {1.0F, 2.0F, 3.0F},
            };

            std::optional<Camera> const framed = frameCameraToBounds(camera, bounds, testWorldUp());

            CHECK(framed.has_value());
            if (!framed.has_value()) {
                return;
            }
            CHECK(math::length(framed->position() - frameBoundsCenter(bounds)) >= kMinimumFrameRadius - 0.001F);
            CHECK(nearPlane(framed->projection()) < farPlane(framed->projection()));
        }

        TEST_CASE("camera frame bounds keeps tiny nonzero assets tightly framed") {
            Camera     camera{};
            Projection projection = camera.projection();
            setAspectRatio(projection, 16.0F / 9.0F);
            camera.setProjection(projection);
            camera.setCameraToWorld(cameraToWorldFromLookAt(
                math::Vec3{0.0F, -1.0F, 0.0F},
                math::Vec3{},
                testWorldUp()
            ));
            CameraFrameBounds const bounds{
                .minimum = {-0.0035F, -0.0005F, -0.003F},
                .maximum = { 0.0065F,  0.0065F, 0.0005F},
            };

            std::optional<Camera> const framed = frameCameraToBounds(camera, bounds, testWorldUp());

            CHECK(framed.has_value());
            if (!framed.has_value()) {
                return;
            }
            CHECK(math::length(framed->position() - frameBoundsCenter(bounds)) < kMinimumFrameRadius);
            CHECK(allCornersFitPerspective(*framed, bounds));
        }

    } // namespace
} // namespace delta::grfx::camera
