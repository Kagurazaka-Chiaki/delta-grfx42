#ifndef DELTA_GRFX_RENDER_IBL_CUBEMAP_MATH_HPP
#define DELTA_GRFX_RENDER_IBL_CUBEMAP_MATH_HPP

#include "core/types.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "render/ibl/cubemap_face.hpp"

namespace delta::grfx::render {

    [[nodiscard]] math::Vec3 cubemapTexelDirection(CubemapFace face, core::u32 x, core::u32 y, core::u32 size) noexcept;

    [[nodiscard]] math::Scalar cubemapTexelSolidAngle(core::u32 x, core::u32 y, core::u32 size) noexcept;

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_IBL_CUBEMAP_MATH_HPP
