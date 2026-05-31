#ifndef DELTA_GRFX_RENDER_DEBUG_GIZMO_HPP
#define DELTA_GRFX_RENDER_DEBUG_GIZMO_HPP

#include "math/scalar.hpp"
#include "render/debug/line.hpp"

#include <array>

namespace delta::grfx::render {

    inline constexpr math::Scalar kDefaultWorldAxisGizmoLength = 1.5F;

    [[nodiscard]] std::array<DebugLineItem, 3> buildWorldAxisGizmoLines(
        math::Scalar axis_length = kDefaultWorldAxisGizmoLength
    ) noexcept;

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_DEBUG_GIZMO_HPP
