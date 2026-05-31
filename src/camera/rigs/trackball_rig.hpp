#ifndef DELTA_GRFX_CAMERA_RIGS_TRACKBALL_RIG_HPP
#define DELTA_GRFX_CAMERA_RIGS_TRACKBALL_RIG_HPP

#include "math/vector.hpp"

namespace delta::grfx::camera {

    class TrackballCameraRig {
      public:
        constexpr TrackballCameraRig() noexcept = default;

        [[nodiscard]] constexpr math::Vec3 target() const noexcept {
            return target_;
        }

        constexpr void setTarget(math::Vec3 target) noexcept {
            target_ = target;
        }

      private:
        math::Vec3 target_{};
    };

} // namespace delta::grfx::camera

#endif // DELTA_GRFX_CAMERA_RIGS_TRACKBALL_RIG_HPP
