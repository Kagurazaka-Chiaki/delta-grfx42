#ifndef DELTA_GRFX_CAMERA_RIG_CONTEXT_HPP
#define DELTA_GRFX_CAMERA_RIG_CONTEXT_HPP

#include "math/scalar.hpp"
#include "math/vector.hpp"

namespace delta::grfx::camera {

    struct CameraRigContext {
        constexpr explicit CameraRigContext(math::Vec3 world_up, math::Scalar delta_time = 0.0F) noexcept
            : world_up(world_up)
            , delta_time(delta_time) {
        }

        math::Vec3   world_up;
        math::Scalar delta_time;
    };

} // namespace delta::grfx::camera

#endif // DELTA_GRFX_CAMERA_RIG_CONTEXT_HPP
