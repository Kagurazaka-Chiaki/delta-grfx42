#ifndef DELTA_GRFX_RENDER_DEBUG_LINE_HPP
#define DELTA_GRFX_RENDER_DEBUG_LINE_HPP

#include "geometry/segment.hpp"

#include "color/color.hpp"

namespace delta::grfx::render {

    struct DebugLineItem {
        geometry::Segment3 segment;
        color::LinearRgba  color;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_DEBUG_LINE_HPP
