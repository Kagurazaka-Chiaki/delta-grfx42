#ifndef DELTA_GRFX_CAMERA_RIGS_FREE_LOOK_RIG_HPP
#define DELTA_GRFX_CAMERA_RIGS_FREE_LOOK_RIG_HPP

#include "camera/camera.hpp"
#include "camera/view.hpp"
#include "math/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"

#include <cmath>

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
            math::Vec3 const forward =
                camera.cameraToWorld().transformVector(math::Vec3{0.0F, 0.0F, -1.0F});
            math::Scalar const horizontal_length = std::sqrt(forward.x * forward.x + forward.y * forward.y);
            if (math::isNearlyZero(horizontal_length) && math::isNearlyZero(forward.z)) {
                return;
            }

            yaw_   = std::atan2(forward.y, forward.x);
            pitch_ = clampedPitch(std::atan2(forward.z, horizontal_length));
        }

        void look(math::Scalar delta_x_pixels, math::Scalar delta_y_pixels) noexcept {
            yaw_ -= delta_x_pixels * kLookRadiansPerPixel;
            pitch_ = clampedPitch(pitch_ - delta_y_pixels * kLookRadiansPerPixel);
        }

        void move(
            Camera           &camera,
            FreeLookMoveInput input,
            math::Scalar      delta_seconds,
            math::Vec3        world_up = math::Vec3{0.0F, 0.0F, 1.0F}
        ) const noexcept {
            if (delta_seconds <= math::Scalar{0}) {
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
                direction += world_up;
            }
            if (input.down) {
                direction -= world_up;
            }

            if (math::isNearlyZero(math::length(direction))) {
                return;
            }

            math::Scalar const speed = kMoveUnitsPerSecond * (input.fast ? kFastMoveMultiplier : math::Scalar{1});
            camera.setPosition(camera.position() + math::normalized(direction) * speed * delta_seconds);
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

        void applyTo(Camera &camera, math::Vec3 world_up = math::Vec3{0.0F, 0.0F, 1.0F}) const noexcept {
            math::Vec3 const forward = forwardVector();
            camera.setCameraToWorld(cameraToWorldFromLookAt(camera.position(), camera.position() + forward, world_up));
        }

      private:
        [[nodiscard]] static constexpr math::Scalar clampedPitch(math::Scalar pitch) noexcept {
            return math::clamp(pitch, -kMaxPitch, kMaxPitch);
        }

        [[nodiscard]] math::Vec3 forwardVector() const noexcept {
            math::Scalar const cos_pitch = std::cos(pitch_);
            return math::Vec3{
                cos_pitch * std::cos(yaw_),
                cos_pitch * std::sin(yaw_),
                std::sin(pitch_),
            };
        }

        static constexpr math::Scalar kLookRadiansPerPixel    = 0.003F;
        static constexpr math::Scalar kMoveUnitsPerSecond     = 4.0F;
        static constexpr math::Scalar kFastMoveMultiplier     = 4.0F;
        static constexpr math::Scalar kPanUnitsPerPixel       = 0.01F;
        static constexpr math::Scalar kDollyUnitsPerWheelStep = 0.5F;
        static constexpr math::Scalar kMaxPitch               = math::kHalfPi - 0.001F;

        math::Scalar yaw_   = 0.0F;
        math::Scalar pitch_ = 0.0F;
    };

} // namespace delta::grfx::camera

#endif // DELTA_GRFX_CAMERA_RIGS_FREE_LOOK_RIG_HPP
