#ifndef DELTA_GRFX_COORDINATE_CANVAS_HPP
#define DELTA_GRFX_COORDINATE_CANVAS_HPP

#include "math/vector.hpp"

#include "coordinate/space.hpp"

namespace delta::grfx::coordinate {

    struct UvRect {
        math::Vec2 minimum{};
        math::Vec2 maximum{1.0F, 1.0F};
    };

    [[nodiscard]] constexpr UvRect fullTextureUvRect(
        CoordinateOrigin2 texture_origin,
        CoordinateOrigin2 canvas_origin
    ) noexcept {
        if (texture_origin == CoordinateOrigin2::BottomLeft && canvas_origin == CoordinateOrigin2::TopLeft) {
            return UvRect{
                .minimum = {0.0F, 1.0F},
                .maximum = {1.0F, 0.0F},
            };
        }

        if (texture_origin == CoordinateOrigin2::TopLeft && canvas_origin == CoordinateOrigin2::BottomLeft) {
            return UvRect{
                .minimum = {0.0F, 1.0F},
                .maximum = {1.0F, 0.0F},
            };
        }

        return UvRect{
            .minimum = {0.0F, 0.0F},
            .maximum = {1.0F, 1.0F},
        };
    }

    template<class TextureSpaceT, class CanvasSpaceT>
    [[nodiscard]] constexpr UvRect fullTextureUvRect() noexcept {
        return fullTextureUvRect(TextureSpaceT::kOrigin, CanvasSpaceT::kOrigin);
    }

} // namespace delta::grfx::coordinate

#endif // DELTA_GRFX_COORDINATE_CANVAS_HPP
