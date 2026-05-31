#ifndef DELTA_GRFX_CAMERA_RIGS_ORBIT_RIG_HPP
#define DELTA_GRFX_CAMERA_RIGS_ORBIT_RIG_HPP

#include "camera/camera.hpp"
#include "camera/view.hpp"
#include "math/scalar.hpp"
#include "math/vector.hpp"

#include <cmath>

namespace delta::grfx::camera {

    // Camera rig types are reusable camera movement and framing primitives.
    // They do not own input bindings, viewport hover/capture state, editor tools,
    // player/pawn ownership, or command routing. Editor/runtime controller layers
    // may choose to drive these primitives from their own interaction context.
    class OrbitCameraRig {
      public:
        constexpr OrbitCameraRig() noexcept = default;

        [[nodiscard]] constexpr math::Vec3 target() const noexcept {
            return target_;
        }

        constexpr void setTarget(math::Vec3 target) noexcept {
            target_ = target;
        }

        [[nodiscard]] constexpr math::Scalar distance() const noexcept {
            return distance_;
        }

        constexpr void setDistance(math::Scalar distance) noexcept {
            distance_ = math::maximum(distance, min_distance_);
        }

        void syncFromCamera(Camera const &camera) noexcept {
            math::Vec3 const   offset        = camera.position() - target_;
            math::Scalar const offset_length = math::length(offset);
            distance_                        = math::maximum(offset_length, min_distance_);

            if (math::isNearlyZero(offset_length)) {
                return;
            }

            math::Scalar const horizontal_length = std::sqrt(offset.x * offset.x + offset.y * offset.y);
            yaw_                                 = std::atan2(offset.y, offset.x);
            pitch_                               = clampedPitch(std::atan2(offset.z, horizontal_length));
        }

        // Orbit rotates the camera around target_. The default target is the
        // world origin; after pan(), following orbit operations rotate around
        // the translated target.
        void orbit(math::Scalar delta_x_pixels, math::Scalar delta_y_pixels) noexcept {
            yaw_ -= delta_x_pixels * kOrbitRadiansPerPixel;
            pitch_ = clampedPitch(pitch_ + delta_y_pixels * kOrbitRadiansPerPixel);
        }

        // Pan translates the camera and target together, preserving view
        // direction and distance.
        void pan(math::Scalar delta_x_pixels, math::Scalar delta_y_pixels, int viewport_height, Camera &camera) noexcept {
            if (viewport_height <= 0) {
                return;
            }

            math::Scalar const world_units_per_pixel =
                (math::Scalar{2} * std::tan(camera.verticalFovY() * math::Scalar{0.5}) * distance_) /
                static_cast<math::Scalar>(viewport_height);
            math::SE3 const  camera_to_world = camera.cameraToWorld();
            math::Vec3 const right           = camera_to_world.transformVector(math::Vec3{1.0F, 0.0F, 0.0F});
            math::Vec3 const up              = camera_to_world.transformVector(math::Vec3{0.0F, 1.0F, 0.0F});
            math::Vec3 const translation =
                (-right * delta_x_pixels + up * delta_y_pixels) * world_units_per_pixel;

            target_ += translation;
            camera.setPosition(camera.position() + translation);
        }

        // Zoom changes only the camera distance to target_.
        void zoom(math::Scalar wheel_delta) noexcept {
            distance_ *= std::pow(kZoomScalePerWheelStep, wheel_delta);
            distance_ = math::maximum(distance_, min_distance_);
        }

        void applyTo(Camera &camera, math::Vec3 world_up = math::Vec3{0.0F, 0.0F, 1.0F}) const noexcept {
            math::Scalar const cos_pitch = std::cos(pitch_);
            math::Vec3 const   offset{
                distance_ * cos_pitch * std::cos(yaw_),
                distance_ * cos_pitch * std::sin(yaw_),
                distance_ * std::sin(pitch_),
            };

            camera.setCameraToWorld(cameraToWorldFromLookAt(target_ + offset, target_, world_up));
        }

      private:
        [[nodiscard]] static constexpr math::Scalar clampedPitch(math::Scalar pitch) noexcept {
            return math::clamp(pitch, -kMaxPitch, kMaxPitch);
        }

        static constexpr math::Scalar kOrbitRadiansPerPixel  = 0.005F;
        static constexpr math::Scalar kZoomScalePerWheelStep = 0.85F;
        static constexpr math::Scalar kMaxPitch              = math::kHalfPi - 0.001F;

        math::Vec3   target_{};
        math::Scalar distance_     = 1.0F;
        math::Scalar min_distance_ = 0.05F;
        math::Scalar yaw_          = 0.0F;
        math::Scalar pitch_        = 0.0F;
    };

} // namespace delta::grfx::camera

#endif // DELTA_GRFX_CAMERA_RIGS_ORBIT_RIG_HPP
