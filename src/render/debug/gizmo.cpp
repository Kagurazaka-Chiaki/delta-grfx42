#include "render/debug/gizmo.hpp"

#include "geometry/segment.hpp"
#include "math/scalar.hpp"
#include "render/debug/line.hpp"
#include "render/debug/palette.hpp"

#include <array>

namespace delta::grfx::render {

    std::array<DebugLineItem, 3> buildWorldAxisGizmoLines(math::Scalar axis_length) noexcept {
        geometry::Point3 const origin{0.0F, 0.0F, 0.0F};
        return {
            DebugLineItem{
                          .segment = geometry::Segment3{origin, geometry::Point3{axis_length, 0.0F, 0.0F}},
                          .color   = kAxisXColor,
                          },
            DebugLineItem{
                          .segment = geometry::Segment3{origin, geometry::Point3{0.0F, axis_length, 0.0F}},
                          .color   = kAxisYColor,
                          },
            DebugLineItem{
                          .segment = geometry::Segment3{origin, geometry::Point3{0.0F, 0.0F, axis_length}},
                          .color   = kAxisZColor,
                          },
        };
    }

} // namespace delta::grfx::render
