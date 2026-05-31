#ifndef DELTA_GRFX_CAMERA_VIEW_HPP
#define DELTA_GRFX_CAMERA_VIEW_HPP

#include "math/lie.hpp"
#include "math/scalar.hpp"
#include "math/vector.hpp"

#include <cmath>

namespace delta::grfx::camera {

    struct CameraView {
        math::SE3 camera_to_world = math::SE3::identity();
    };

    namespace detail {

        [[nodiscard]] inline math::SO3 rotationFromCameraBasis(math::Vec3 right, math::Vec3 up, math::Vec3 back) noexcept {
            math::Scalar const m00 = right.x;
            math::Scalar const m01 = up.x;
            math::Scalar const m02 = back.x;
            math::Scalar const m10 = right.y;
            math::Scalar const m11 = up.y;
            math::Scalar const m12 = back.y;
            math::Scalar const m20 = right.z;
            math::Scalar const m21 = up.z;
            math::Scalar const m22 = back.z;

            math::Quat         quat{};
            math::Scalar const trace = m00 + m11 + m22;
            if (trace > math::Scalar{0}) {
                math::Scalar const scale = std::sqrt(trace + math::Scalar{1}) * math::Scalar{2};
                quat.w                   = math::Scalar{0.25} * scale;
                quat.x                   = (m21 - m12) / scale;
                quat.y                   = (m02 - m20) / scale;
                quat.z                   = (m10 - m01) / scale;
            } else if (m00 > m11 && m00 > m22) {
                math::Scalar const scale = std::sqrt(math::Scalar{1} + m00 - m11 - m22) * math::Scalar{2};
                quat.w                   = (m21 - m12) / scale;
                quat.x                   = math::Scalar{0.25} * scale;
                quat.y                   = (m01 + m10) / scale;
                quat.z                   = (m02 + m20) / scale;
            } else if (m11 > m22) {
                math::Scalar const scale = std::sqrt(math::Scalar{1} + m11 - m00 - m22) * math::Scalar{2};
                quat.w                   = (m02 - m20) / scale;
                quat.x                   = (m01 + m10) / scale;
                quat.y                   = math::Scalar{0.25} * scale;
                quat.z                   = (m12 + m21) / scale;
            } else {
                math::Scalar const scale = std::sqrt(math::Scalar{1} + m22 - m00 - m11) * math::Scalar{2};
                quat.w                   = (m10 - m01) / scale;
                quat.x                   = (m02 + m20) / scale;
                quat.y                   = (m12 + m21) / scale;
                quat.z                   = math::Scalar{0.25} * scale;
            }

            return math::SO3::fromQuat(quat);
        }

    } // namespace detail

    [[nodiscard]] inline math::SE3 cameraToWorldFromLookAt(math::Vec3 eye, math::Vec3 target, math::Vec3 world_up) noexcept {
        math::Vec3 const forward = math::normalized(target - eye);
        if (math::isNearlyZero(math::normSquared(forward))) {
            return math::SE3::fromRotationTranslation(math::SO3::identity(), eye);
        }

        math::Vec3 right = math::normalized(math::cross(forward, world_up));
        if (math::isNearlyZero(math::normSquared(right))) {
            math::Vec3 const fallback_up = std::abs(forward.z) < math::Scalar{0.9} ? math::Vec3{0.0F, 0.0F, 1.0F}
                                                                                   : math::Vec3{0.0F, 1.0F, 0.0F};
            right                        = math::normalized(math::cross(forward, fallback_up));
        }

        math::Vec3 const back = -forward;
        math::Vec3 const up   = math::cross(back, right);
        return math::SE3::fromRotationTranslation(detail::rotationFromCameraBasis(right, up, back), eye);
    }

} // namespace delta::grfx::camera

#endif // DELTA_GRFX_CAMERA_VIEW_HPP
