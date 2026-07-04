#ifndef DELTA_GRFX_CAMERA_RIGS_ORBIT_RIG_HPP
#define DELTA_GRFX_CAMERA_RIGS_ORBIT_RIG_HPP

#include "camera/camera.hpp"
#include "camera/projection_policy.hpp"
#include "math/lie.hpp"
#include "math/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"

#include <cmath>
#include <optional>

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
            if (!math::isNearlyZero(math::normSquared(offset_))) {
                offset_ = math::normalized(offset_) * distance_;
            }
        }

        void syncFromCamera(Camera const &camera) noexcept {
            math::Vec3 const   offset        = camera.position() - target_;
            math::Scalar const offset_length = math::length(offset);
            distance_                        = math::maximum(offset_length, min_distance_);

            if (math::isNearlyZero(offset_length)) {
                return;
            }

            offset_ = offset;
        }

        // Orbit rotates the camera around target_. The default target is the
        // world origin; after pan(), following orbit operations rotate around
        // the translated target.
        void orbit(math::Scalar delta_x_pixels, math::Scalar delta_y_pixels, math::Vec3 world_up, Camera &camera) noexcept {
            math::Vec3 offset = camera.position() - target_;
            if (math::isNearlyZero(math::normSquared(offset))) {
                offset = offset_;
            }
            if (math::isNearlyZero(math::normSquared(offset))) {
                return;
            }

            math::Vec3 const up  = normalizedOr(world_up, math::Vec3{0.0F, 0.0F, 1.0F});
            math::SO3 const  yaw = math::SO3::fromAxisAngle(up, -delta_x_pixels * kOrbitRadiansPerPixel);

            math::Vec3 const camera_right = camera.cameraToWorld().transformVector(math::Vec3{1.0F, 0.0F, 0.0F});
            math::Vec3 const right        = normalizedOr(yaw.rotate(camera_right), math::Vec3{1.0F, 0.0F, 0.0F});
            math::SO3 const  pitch        = math::SO3::fromAxisAngle(right, -delta_y_pixels * kOrbitRadiansPerPixel);
            math::SO3 const  delta        = pitch * yaw;

            offset_   = delta.rotate(offset);
            distance_ = math::maximum(math::length(offset_), min_distance_);
            camera.setPosition(target_ + offset_);
            camera.setOrientation(delta * camera.orientation());
        }

        // Pan translates the camera and target together, preserving view
        // direction and distance.
        void pan(math::Scalar delta_x_pixels, math::Scalar delta_y_pixels, int viewport_height, Camera &camera) noexcept {
            if (viewport_height <= 0) {
                return;
            }

            std::optional<math::Scalar> const vertical_fov_y =
                ProjectionPolicyView{camera.projection()}.perspectiveVerticalFovY();
            if (!vertical_fov_y.has_value()) {
                return;
            }

            math::Scalar const world_units_per_pixel =
                (math::Scalar{2} * std::tan(*vertical_fov_y * math::Scalar{0.5}) * distance_) /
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
        void zoom(math::Scalar wheel_delta, Camera &camera) noexcept {
            math::Vec3 offset = camera.position() - target_;
            if (math::isNearlyZero(math::normSquared(offset))) {
                offset = offset_;
            }
            if (math::isNearlyZero(math::normSquared(offset))) {
                offset = {0.0F, -distance_, 0.0F};
            }

            distance_ = math::maximum(math::length(offset) * std::pow(kZoomScalePerWheelStep, wheel_delta), min_distance_);
            offset_   = math::normalized(offset) * distance_;
            camera.setPosition(target_ + offset_);
        }

      private:
        [[nodiscard]] static math::Vec3 normalizedOr(math::Vec3 value, math::Vec3 fallback) noexcept {
            if (math::isNearlyZero(math::normSquared(value))) {
                return fallback;
            }
            return math::normalized(value);
        }

        static constexpr math::Scalar kOrbitRadiansPerPixel  = 0.005F;
        static constexpr math::Scalar kZoomScalePerWheelStep = 0.85F;

        math::Vec3   target_{};
        math::Vec3   offset_{0.0F, -1.0F, 0.0F};
        math::Scalar distance_     = 1.0F;
        math::Scalar min_distance_ = 0.05F;
    };

} // namespace delta::grfx::camera

#endif // DELTA_GRFX_CAMERA_RIGS_ORBIT_RIG_HPP
