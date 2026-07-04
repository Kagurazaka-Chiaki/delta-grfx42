#ifndef DELTA_GRFX_CAMERA_FRAMING_HPP
#define DELTA_GRFX_CAMERA_FRAMING_HPP

#include "camera/camera.hpp"
#include "camera/projection_policy.hpp"
#include "camera/view.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace delta::grfx::camera {

    inline constexpr math::Scalar kDefaultFrameMargin = 1.2F;
    inline constexpr math::Scalar kMinimumFrameRadius = 0.05F;

    struct CameraFrameBounds {
        math::Vec3 minimum{};
        math::Vec3 maximum{};

        [[nodiscard]] bool isValid() const noexcept {
            return minimum.x <= maximum.x && minimum.y <= maximum.y && minimum.z <= maximum.z;
        }
    };

    [[nodiscard]] inline bool isFiniteFramePoint(math::Vec3 value) noexcept {
        return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
    }

    [[nodiscard]] inline bool isFiniteFrameBounds(CameraFrameBounds const &bounds) noexcept {
        return bounds.isValid() && isFiniteFramePoint(bounds.minimum) && isFiniteFramePoint(bounds.maximum);
    }

    [[nodiscard]] inline std::array<math::Vec3, 8> frameBoundsCorners(CameraFrameBounds const &bounds) noexcept {
        math::Vec3 const min = bounds.minimum;
        math::Vec3 const max = bounds.maximum;
        return {
            math::Vec3{min.x, min.y, min.z},
            math::Vec3{max.x, min.y, min.z},
            math::Vec3{min.x, max.y, min.z},
            math::Vec3{max.x, max.y, min.z},
            math::Vec3{min.x, min.y, max.z},
            math::Vec3{max.x, min.y, max.z},
            math::Vec3{min.x, max.y, max.z},
            math::Vec3{max.x, max.y, max.z},
        };
    }

    [[nodiscard]] inline math::Vec3 frameBoundsCenter(CameraFrameBounds const &bounds) noexcept {
        return (bounds.minimum + bounds.maximum) * math::Scalar{0.5F};
    }

    [[nodiscard]] inline math::Scalar frameBoundsRadius(CameraFrameBounds const &bounds, math::Vec3 center) noexcept {
        if (!isFiniteFrameBounds(bounds)) {
            return math::Scalar{0};
        }

        math::Scalar radius = 0.0F;
        for (math::Vec3 const corner: frameBoundsCorners(bounds)) {
            radius = std::max(radius, math::length(corner - center));
        }
        return radius;
    }

    [[nodiscard]] inline std::optional<math::Scalar> cameraFrameDistance(
        math::Scalar vertical_fov_y,
        math::Scalar radius,
        math::Scalar margin = kDefaultFrameMargin
    ) noexcept {
        if (!std::isfinite(vertical_fov_y) || !std::isfinite(radius) || !std::isfinite(margin)) {
            return std::nullopt;
        }

        math::Scalar const safe_radius = math::maximum(radius, kMinimumFrameRadius);
        math::Scalar const fov_scale   = std::tan(vertical_fov_y * math::Scalar{0.5F});
        if (!std::isfinite(fov_scale)) {
            return std::nullopt;
        }
        if (math::isNearlyZero(fov_scale)) {
            return safe_radius;
        }
        return (safe_radius / fov_scale) * margin;
    }

    [[nodiscard]] inline math::Vec3 cameraFrameForward(Camera const &camera, math::Vec3 center) noexcept {
        math::Vec3 forward = center - camera.position();
        if (!isFiniteFramePoint(forward) || math::isNearlyZero(math::normSquared(forward))) {
            forward = camera.cameraToWorld().transformVector(math::Vec3{0.0F, 0.0F, -1.0F});
        }
        if (!isFiniteFramePoint(forward) || math::isNearlyZero(math::normSquared(forward))) {
            forward = math::Vec3{0.0F, -1.0F, 0.0F};
        }
        return math::normalized(forward);
    }

    struct CameraFrameBasis {
        math::Vec3 forward{};
        math::Vec3 right{};
        math::Vec3 up{};
    };

    [[nodiscard]] inline std::optional<CameraFrameBasis> makeCameraFrameBasis(
        math::Vec3 forward,
        math::Vec3 world_up
    ) noexcept {
        if (!isFiniteFramePoint(forward) || !isFiniteFramePoint(world_up) ||
            math::isNearlyZero(math::normSquared(forward))) {
            return std::nullopt;
        }

        forward          = math::normalized(forward);
        math::Vec3 right = math::normalized(math::cross(forward, world_up));
        if (!isFiniteFramePoint(right) || math::isNearlyZero(math::normSquared(right))) {
            math::Vec3 const fallback_up = std::abs(forward.z) < math::Scalar{0.9F}
                                             ? math::Vec3{0.0F, 0.0F, 1.0F}
                                             : math::Vec3{0.0F, 1.0F, 0.0F};
            right                        = math::normalized(math::cross(forward, fallback_up));
        }
        if (!isFiniteFramePoint(right) || math::isNearlyZero(math::normSquared(right))) {
            return std::nullopt;
        }

        math::Vec3 const back = -forward;
        math::Vec3 const up   = math::cross(back, right);
        if (!isFiniteFramePoint(up) || math::isNearlyZero(math::normSquared(up))) {
            return std::nullopt;
        }

        return CameraFrameBasis{.forward = forward, .right = right, .up = up};
    }

    [[nodiscard]] inline std::optional<math::Scalar> cameraFrameDistanceForBounds(
        CameraFrameBounds const &bounds,
        Camera const            &camera,
        math::Vec3               center,
        math::Vec3               forward,
        math::Vec3               world_up,
        math::Scalar             margin = kDefaultFrameMargin
    ) noexcept {
        if (!isFiniteFrameBounds(bounds) || !isFiniteFramePoint(center) || !std::isfinite(margin)) {
            return std::nullopt;
        }

        std::optional<math::Scalar> const vertical_fov_y =
            ProjectionPolicyView{camera.projection()}.perspectiveVerticalFovY();
        if (!vertical_fov_y.has_value()) {
            return std::nullopt;
        }

        math::Scalar const aspect_ratio = aspectRatio(camera.projection());
        if (!std::isfinite(*vertical_fov_y) || !std::isfinite(aspect_ratio) || aspect_ratio <= math::Scalar{0}) {
            return std::nullopt;
        }

        math::Scalar const vertical_scale   = std::tan(*vertical_fov_y * math::Scalar{0.5F});
        math::Scalar const horizontal_scale = vertical_scale * aspect_ratio;
        if (!std::isfinite(vertical_scale) || !std::isfinite(horizontal_scale) ||
            math::isNearlyZero(vertical_scale) || math::isNearlyZero(horizontal_scale)) {
            return std::nullopt;
        }

        std::optional<CameraFrameBasis> const basis = makeCameraFrameBasis(forward, world_up);
        if (!basis.has_value()) {
            return std::nullopt;
        }

        math::Scalar required_distance = 0.0F;
        for (math::Vec3 const corner: frameBoundsCorners(bounds)) {
            math::Vec3 const   delta      = corner - center;
            math::Scalar const x          = math::dot(delta, basis->right);
            math::Scalar const y          = math::dot(delta, basis->up);
            math::Scalar const z          = math::dot(delta, basis->forward);
            math::Scalar const horizontal = (std::abs(x) / horizontal_scale) - z;
            math::Scalar const vertical   = (std::abs(y) / vertical_scale) - z;
            required_distance             = std::max(required_distance, std::max(horizontal, vertical));
        }

        math::Scalar const                radius           = frameBoundsRadius(bounds, center);
        std::optional<math::Scalar> const minimum_distance = cameraFrameDistance(*vertical_fov_y, 0.0F, margin);
        if (!minimum_distance.has_value()) {
            return std::nullopt;
        }

        math::Scalar distance = required_distance * margin;
        if (math::isNearlyZero(radius) || math::isNearlyZero(distance)) {
            distance = *minimum_distance;
        }
        return distance;
    }

    [[nodiscard]] inline std::optional<Camera> frameCameraToSphere(
        Camera       camera,
        math::Vec3   center,
        math::Scalar radius,
        math::Vec3   world_up,
        math::Scalar margin = kDefaultFrameMargin
    ) noexcept {
        if (!isFiniteFramePoint(center) || !isFiniteFramePoint(world_up)) {
            return std::nullopt;
        }

        std::optional<math::Scalar> const vertical_fov_y =
            ProjectionPolicyView{camera.projection()}.perspectiveVerticalFovY();
        if (!vertical_fov_y.has_value()) {
            return std::nullopt;
        }

        std::optional<math::Scalar> const distance = cameraFrameDistance(*vertical_fov_y, radius, margin);
        if (!distance.has_value() || !std::isfinite(*distance)) {
            return std::nullopt;
        }
        math::Scalar const safe_radius = math::maximum(radius, kMinimumFrameRadius);

        math::Vec3 const forward = cameraFrameForward(camera, center);
        math::Vec3 const eye     = center - forward * *distance;
        if (!isFiniteFramePoint(eye)) {
            return std::nullopt;
        }

        camera.setCameraToWorld(cameraToWorldFromLookAt(eye, center, world_up));
        math::Scalar const near_plane = math::maximum(math::Scalar{0.001F}, *distance - safe_radius * math::Scalar{2.0F});
        math::Scalar const far_plane  = math::maximum(near_plane + math::Scalar{0.1F}, *distance + safe_radius * math::Scalar{4.0F});
        Projection         projection = camera.projection();
        setNearPlane(projection, near_plane);
        setFarPlane(projection, far_plane);
        camera.setProjection(projection);
        return camera;
    }

    [[nodiscard]] inline std::optional<Camera> frameCameraToBounds(
        Camera                   camera,
        CameraFrameBounds const &bounds,
        math::Vec3               world_up,
        math::Scalar             margin = kDefaultFrameMargin
    ) noexcept {
        if (!isFiniteFrameBounds(bounds) || !isFiniteFramePoint(world_up)) {
            return std::nullopt;
        }

        math::Vec3 const                  center  = frameBoundsCenter(bounds);
        math::Vec3 const                  forward = cameraFrameForward(camera, center);
        std::optional<math::Scalar> const distance =
            cameraFrameDistanceForBounds(bounds, camera, center, forward, world_up, margin);
        if (!distance.has_value() || !std::isfinite(*distance)) {
            return std::nullopt;
        }

        math::Vec3 const eye = center - forward * *distance;
        if (!isFiniteFramePoint(eye)) {
            return std::nullopt;
        }

        math::Scalar depth_extent = 0.0F;
        for (math::Vec3 const corner: frameBoundsCorners(bounds)) {
            depth_extent = std::max(depth_extent, std::abs(math::dot(corner - center, forward)));
        }
        math::Scalar const safe_radius = math::maximum(frameBoundsRadius(bounds, center), kMinimumFrameRadius);
        depth_extent                   = math::maximum(depth_extent, kMinimumFrameRadius);

        camera.setCameraToWorld(cameraToWorldFromLookAt(eye, center, world_up));
        math::Scalar const near_plane =
            math::maximum(math::Scalar{0.001F}, *distance - depth_extent - safe_radius * math::Scalar{0.5F});
        math::Scalar const far_plane =
            math::maximum(near_plane + math::Scalar{0.1F}, *distance + depth_extent + safe_radius * math::Scalar{2.0F});
        Projection projection = camera.projection();
        setNearPlane(projection, near_plane);
        setFarPlane(projection, far_plane);
        camera.setProjection(projection);
        return camera;
    }

} // namespace delta::grfx::camera

#endif // DELTA_GRFX_CAMERA_FRAMING_HPP
