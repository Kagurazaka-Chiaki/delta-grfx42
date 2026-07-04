#ifndef DELTA_GRFX_CAMERA_RIGS_FREE_LOOK_RIG_HPP
#define DELTA_GRFX_CAMERA_RIGS_FREE_LOOK_RIG_HPP

#include "camera/camera.hpp"
#include "camera/rig_context.hpp"
#include "math/lie.hpp"
#include "math/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"

namespace delta::grfx::camera {

    struct FreeLookMoveInput {
        bool forward  = false;
        bool backward = false;
        bool left     = false;
        bool right    = false;
        bool down     = false;
        bool up       = false;
        bool fast     = false;
    };

    class FreeLookCameraRig {
      public:
        constexpr FreeLookCameraRig() noexcept = default;

        void syncFromCamera(Camera const &camera) noexcept {
            orientation_ = camera.orientation();
        }

        void look(math::Scalar delta_x_pixels, math::Scalar delta_y_pixels, math::Vec3 world_up) noexcept {
            if (math::isNearlyZero(math::normSquared(world_up))) {
                world_up = {0.0F, 0.0F, 1.0F};
            }
            math::Vec3 const up  = math::normalized(world_up);
            math::SO3 const  yaw = math::SO3::fromAxisAngle(up, -delta_x_pixels * kLookRadiansPerPixel);

            math::Vec3 right = yaw.rotate(orientation_.rotate(math::Vec3{1.0F, 0.0F, 0.0F}));
            if (math::isNearlyZero(math::normSquared(right))) {
                right = {1.0F, 0.0F, 0.0F};
            }
            right = math::normalized(right);

            math::SO3 const pitch = math::SO3::fromAxisAngle(right, -delta_y_pixels * kLookRadiansPerPixel);
            orientation_          = (pitch * yaw) * orientation_;
        }

        void move(Camera &camera, FreeLookMoveInput input, CameraRigContext context) const noexcept {
            if (context.delta_time <= math::Scalar{0}) {
                return;
            }

            math::SE3 const  camera_to_world = camera.cameraToWorld();
            math::Vec3 const forward         = camera_to_world.transformVector(math::Vec3{0.0F, 0.0F, -1.0F});
            math::Vec3 const right           = camera_to_world.transformVector(math::Vec3{1.0F, 0.0F, 0.0F});
            math::Vec3       direction{};

            if (input.forward) {
                direction += forward;
            }
            if (input.backward) {
                direction -= forward;
            }
            if (input.right) {
                direction += right;
            }
            if (input.left) {
                direction -= right;
            }
            if (input.up) {
                direction += context.world_up;
            }
            if (input.down) {
                direction -= context.world_up;
            }

            if (math::isNearlyZero(math::length(direction))) {
                return;
            }

            math::Scalar const speed = kMoveUnitsPerSecond * (input.fast ? kFastMoveMultiplier : math::Scalar{1});
            camera.setPosition(camera.position() + math::normalized(direction) * speed * context.delta_time);
        }

        void pan(math::Scalar delta_x_pixels, math::Scalar delta_y_pixels, Camera &camera) const noexcept {
            math::SE3 const  camera_to_world = camera.cameraToWorld();
            math::Vec3 const right           = camera_to_world.transformVector(math::Vec3{1.0F, 0.0F, 0.0F});
            math::Vec3 const up              = camera_to_world.transformVector(math::Vec3{0.0F, 1.0F, 0.0F});
            math::Vec3 const translation =
                (-right * delta_x_pixels + up * delta_y_pixels) * kPanUnitsPerPixel;
            camera.setPosition(camera.position() + translation);
        }

        void dolly(math::Scalar wheel_delta, Camera &camera) const noexcept {
            math::Vec3 const forward =
                camera.cameraToWorld().transformVector(math::Vec3{0.0F, 0.0F, -1.0F});
            camera.setPosition(camera.position() + forward * wheel_delta * kDollyUnitsPerWheelStep);
        }

        void applyTo(Camera &camera, CameraRigContext context) const noexcept {
            (void) context;
            camera.setOrientation(orientation_);
        }

      private:
        static constexpr math::Scalar kLookRadiansPerPixel    = 0.003F;
        static constexpr math::Scalar kMoveUnitsPerSecond     = 4.0F;
        static constexpr math::Scalar kFastMoveMultiplier     = 4.0F;
        static constexpr math::Scalar kPanUnitsPerPixel       = 0.01F;
        static constexpr math::Scalar kDollyUnitsPerWheelStep = 0.5F;

        math::SO3 orientation_ = math::SO3::identity();
    };

} // namespace delta::grfx::camera

#endif // DELTA_GRFX_CAMERA_RIGS_FREE_LOOK_RIG_HPP
