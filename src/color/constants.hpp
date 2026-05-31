#ifndef DELTA_GRFX_COLOR_CONSTANTS_HPP
#define DELTA_GRFX_COLOR_CONSTANTS_HPP

#include "color/rgba.hpp"

namespace delta::grfx::color {

    inline constexpr LinearRgba kLinearBlack{0.0F, 0.0F, 0.0F, 1.0F};
    inline constexpr LinearRgba kLinearWhite{1.0F, 1.0F, 1.0F, 1.0F};
    inline constexpr LinearRgba kLinearRed{1.0F, 0.0F, 0.0F, 1.0F};
    inline constexpr LinearRgba kLinearGreen{0.0F, 1.0F, 0.0F, 1.0F};
    inline constexpr LinearRgba kLinearBlue{0.0F, 0.0F, 1.0F, 1.0F};
    inline constexpr LinearRgba kLinearTransparent{0.0F, 0.0F, 0.0F, 0.0F};

} // namespace delta::grfx::color

#endif // DELTA_GRFX_COLOR_CONSTANTS_HPP
