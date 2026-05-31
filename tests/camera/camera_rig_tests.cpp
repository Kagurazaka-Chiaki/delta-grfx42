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

        [[nodiscard]] math::Vec3 cameraForward(Camera const &camera) {
            return camera.cameraToWorld().transformVector(math::Vec3{0.0F, 0.0F, -1.0F});
        }

        [[nodiscard]] math::SE3 testCameraToWorld() {
            return cameraToWorldFromLookAt(
                math::Vec3{1.0F, std::sqrt(2.0F), std::sqrt(3.0F)},
                math::Vec3{},
                math::Vec3{0.0F, 0.0F, 1.0F}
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

            rig.orbit(40.0F, -20.0F);
            rig.applyTo(camera, math::Vec3{0.0F, 0.0F, 1.0F});

            math::Vec3 const target_to_camera = camera.position() - rig.target();
            math::Vec3 const expected_forward = math::normalized(rig.target() - camera.position());

            CHECK(math::isNearlyEqual(math::length(target_to_camera), initial_distance));
            CHECK(math::isNearlyEqual(cameraForward(camera), expected_forward));
        }

        TEST_CASE("Orbit camera rig zooms and clamps distance") {
            OrbitCameraRig rig{};

            rig.zoom(1.0F);
            CHECK(rig.distance() < 1.0F);

            rig.zoom(-1.0F);
            CHECK(math::isNearlyEqual(rig.distance(), 1.0F));

            rig.zoom(1000.0F);
            CHECK(math::isNearlyEqual(rig.distance(), 0.05F));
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
            rig.look(40.0F, -20.0F);
            rig.applyTo(camera);

            CHECK(!math::isNearlyEqual(cameraForward(camera), initial_forward));
        }

        TEST_CASE("Free-look camera rig treats positive screen y as looking down") {
            Camera            camera{};
            FreeLookCameraRig rig{};

            rig.look(0.0F, 20.0F);
            rig.applyTo(camera);

            CHECK(cameraForward(camera).z < 0.0F);
        }

        TEST_CASE("Free-look camera rig clamps pitch to finite view direction") {
            Camera            camera{};
            FreeLookCameraRig rig{};

            rig.look(0.0F, 100000.0F);
            rig.applyTo(camera);

            math::Vec3 const forward = cameraForward(camera);
            CHECK(std::isfinite(forward.x));
            CHECK(std::isfinite(forward.y));
            CHECK(std::isfinite(forward.z));
            CHECK(forward.z < 1.0F);
        }

        TEST_CASE("Free-look camera rig moves along camera and world axes") {
            Camera            camera{};
            FreeLookCameraRig rig{};

            rig.move(camera, FreeLookMoveInput{.forward = true}, 1.0F);
            CHECK(math::isNearlyEqual(camera.position(), math::Vec3{0.0F, 0.0F, -4.0F}));

            camera.setPosition({});
            rig.move(camera, FreeLookMoveInput{.right = true}, 1.0F);
            CHECK(math::isNearlyEqual(camera.position(), math::Vec3{4.0F, 0.0F, 0.0F}));

            camera.setPosition({});
            rig.move(camera, FreeLookMoveInput{.up = true}, 1.0F);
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
