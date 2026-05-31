#ifndef DELTA_GRFX_RENDER_DEBUG_PALETTE_HPP
#define DELTA_GRFX_RENDER_DEBUG_PALETTE_HPP

#include "color/color.hpp"

namespace delta::grfx::render {

    inline constexpr color::LinearRgba kAxisXColor = color::kLinearRed;
    inline constexpr color::LinearRgba kAxisYColor = color::kLinearGreen;
    inline constexpr color::LinearRgba kAxisZColor = color::LinearRgba{0.0F, 0.35F, 1.0F, 1.0F};

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_DEBUG_PALETTE_HPP
