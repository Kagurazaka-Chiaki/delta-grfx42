#include "camera/camera.hpp"
#include "camera/rig.hpp"
#include "camera/view.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"

#include <doctest/doctest.h>

#include <cmath>

namespace delta::grfx::camera {
    namespace {

        [[nodiscard]] constexpr math::Vec3 testWorldUp() noexcept {
            return {0.0F, 0.0F, 1.0F};
        }

        [[nodiscard]] constexpr CameraRigContext testRigContext(math::Scalar delta_time = 0.0F) noexcept {
            return CameraRigContext{testWorldUp(), delta_time};
        }

        [[nodiscard]] math::Vec3 cameraForward(Camera const &camera) {
            return camera.cameraToWorld().transformVector(math::Vec3{0.0F, 0.0F, -1.0F});
        }

        [[nodiscard]] math::SE3 testCameraToWorld() {
            return cameraToWorldFromLookAt(
                math::Vec3{1.0F, std::sqrt(2.0F), std::sqrt(3.0F)},
                math::Vec3{},
                testWorldUp()
            );
        }

        TEST_CASE("Orbit camera rig defaults to origin target and unit distance") {
            OrbitCameraRig const rig{};

            CHECK(rig.target() == math::Vec3{});
            CHECK(rig.distance() == 1.0F);
        }

        TEST_CASE("Orbit camera rig stores target and distance") {
            OrbitCameraRig rig{};

            rig.setTarget(math::Vec3{1.0F, 2.0F, 3.0F});
            rig.setDistance(4.0F);

            CHECK(rig.target() == math::Vec3{1.0F, 2.0F, 3.0F});
            CHECK(rig.distance() == 4.0F);
        }

        TEST_CASE("Orbit camera rig syncs from world camera") {
            Camera camera{};
            camera.setCameraToWorld(testCameraToWorld());
            OrbitCameraRig rig{};

            rig.syncFromCamera(camera);

            CHECK(rig.target() == math::Vec3{});
            CHECK(math::isNearlyEqual(rig.distance(), math::length(camera.position())));
        }

        TEST_CASE("Orbit camera rig keeps camera looking at target after orbit") {
            Camera camera{};
            camera.setCameraToWorld(testCameraToWorld());
            OrbitCameraRig rig{};
            rig.syncFromCamera(camera);
            math::Scalar const initial_distance = rig.distance();

            rig.orbit(40.0F, -20.0F, testWorldUp(), camera);

            math::Vec3 const target_to_camera = camera.position() - rig.target();
            math::Vec3 const expected_forward = math::normalized(rig.target() - camera.position());

            CHECK(math::isNearlyEqual(math::length(target_to_camera), initial_distance));
            CHECK(math::isNearlyEqual(cameraForward(camera), expected_forward));
        }

        TEST_CASE("Orbit camera rig preserves camera roll while orbiting") {
            Camera camera{};
            camera.setCameraToWorld(testCameraToWorld());
            math::SO3 const rolled_orientation =
                camera.orientation() * math::SO3::fromAxisAngle(math::Vec3{0.0F, 0.0F, -1.0F}, 0.7F);
            camera.setOrientation(rolled_orientation);
            OrbitCameraRig rig{};
            rig.syncFromCamera(camera);

            rig.orbit(30.0F, -10.0F, testWorldUp(), camera);

            math::Vec3 const expected_forward = math::normalized(rig.target() - camera.position());
            math::Vec3 const camera_right =
                camera.cameraToWorld().transformVector(math::Vec3{1.0F, 0.0F, 0.0F});
            math::Vec3 const look_at_right =
                cameraToWorldFromLookAt(camera.position(), rig.target(), testWorldUp())
                    .transformVector(math::Vec3{1.0F, 0.0F, 0.0F});

            CHECK(math::isNearlyEqual(cameraForward(camera), expected_forward));
            CHECK(!math::isNearlyEqual(camera_right, look_at_right));
        }

        TEST_CASE("Orbit camera rig zooms and clamps distance without changing orientation") {
            OrbitCameraRig  rig{};
            Camera          camera{};
            math::SO3 const initial_orientation = camera.orientation();

            rig.zoom(1.0F, camera);
            CHECK(rig.distance() < 1.0F);
            CHECK(math::isNearlyEqual(camera.orientation(), initial_orientation));

            rig.zoom(-1.0F, camera);
            CHECK(math::isNearlyEqual(rig.distance(), 1.0F));
            CHECK(math::isNearlyEqual(camera.orientation(), initial_orientation));

            rig.zoom(1000.0F, camera);
            CHECK(math::isNearlyEqual(rig.distance(), 0.05F));
            CHECK(math::isNearlyEqual(camera.orientation(), initial_orientation));
        }

        TEST_CASE("Orbit camera rig pans target and camera together") {
            Camera camera{};
            camera.setCameraToWorld(testCameraToWorld());
            OrbitCameraRig rig{};
            rig.syncFromCamera(camera);
            math::Vec3 const initial_target   = rig.target();
            math::Vec3 const initial_position = camera.position();
            math::Vec3 const initial_offset   = initial_position - initial_target;

            rig.pan(24.0F, -16.0F, 720, camera);

            CHECK(rig.target() != initial_target);
            CHECK(camera.position() != initial_position);
            CHECK(math::isNearlyEqual(camera.position() - rig.target(), initial_offset));
            CHECK(math::isNearlyEqual(rig.distance(), math::length(initial_offset)));
        }

        TEST_CASE("Trackball camera rig placeholder keeps origin target") {
            TrackballCameraRig const rig{};

            CHECK(rig.target() == math::Vec3{});
        }

        TEST_CASE("Trackball camera rig placeholder stores target") {
            TrackballCameraRig rig{};

            rig.setTarget(math::Vec3{1.0F, 2.0F, 3.0F});

            CHECK(rig.target() == math::Vec3{1.0F, 2.0F, 3.0F});
        }

        TEST_CASE("Free-look camera rig placeholder is default constructible") {
            [[maybe_unused]] FreeLookCameraRig const rig{};
        }

        TEST_CASE("Free-look camera rig syncs and applies look deltas") {
            Camera camera{};
            camera.setCameraToWorld(testCameraToWorld());
            math::Vec3 const  initial_forward = cameraForward(camera);
            FreeLookCameraRig rig{};

            rig.syncFromCamera(camera);
            rig.look(40.0F, -20.0F, testWorldUp());
            rig.applyTo(camera, testRigContext());

            CHECK(!math::isNearlyEqual(cameraForward(camera), initial_forward));
        }

        TEST_CASE("Free-look camera rig treats positive screen y as looking down") {
            Camera            camera{};
            FreeLookCameraRig rig{};

            rig.look(0.0F, 20.0F, testWorldUp());
            rig.applyTo(camera, testRigContext());

            CHECK(cameraForward(camera).z < 0.0F);
        }

        TEST_CASE("Free-look camera rig keeps large look deltas finite") {
            Camera            camera{};
            FreeLookCameraRig rig{};

            rig.look(0.0F, 100000.0F, testWorldUp());
            rig.applyTo(camera, testRigContext());

            math::Vec3 const forward = cameraForward(camera);
            CHECK(std::isfinite(forward.x));
            CHECK(std::isfinite(forward.y));
            CHECK(std::isfinite(forward.z));
        }

        TEST_CASE("Free-look camera rig moves along camera and world axes") {
            Camera            camera{};
            FreeLookCameraRig rig{};

            rig.move(camera, FreeLookMoveInput{.forward = true}, testRigContext(1.0F));
            CHECK(math::isNearlyEqual(camera.position(), math::Vec3{0.0F, 0.0F, -4.0F}));

            camera.setPosition({});
            rig.move(camera, FreeLookMoveInput{.right = true}, testRigContext(1.0F));
            CHECK(math::isNearlyEqual(camera.position(), math::Vec3{4.0F, 0.0F, 0.0F}));

            camera.setPosition({});
            rig.move(camera, FreeLookMoveInput{.up = true}, testRigContext(1.0F));
            CHECK(math::isNearlyEqual(camera.position(), math::Vec3{0.0F, 0.0F, 4.0F}));
        }

        TEST_CASE("Free-look camera rig dollies along camera forward") {
            Camera            camera{};
            FreeLookCameraRig rig{};

            rig.dolly(2.0F, camera);

            CHECK(math::isNearlyEqual(camera.position(), math::Vec3{0.0F, 0.0F, -1.0F}));
        }

    } // namespace
} // namespace delta::grfx::camera
