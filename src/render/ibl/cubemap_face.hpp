#ifndef DELTA_GRFX_RENDER_IBL_CUBEMAP_FACE_HPP
#define DELTA_GRFX_RENDER_IBL_CUBEMAP_FACE_HPP

#include "core/types.hpp"

namespace delta::grfx::render {

    enum class CubemapFace {
        PositiveX,
        NegativeX,
        PositiveY,
        NegativeY,
        PositiveZ,
        NegativeZ,
    };

    inline constexpr core::u32 kCubemapFaceCount = 6;

    [[nodiscard]] constexpr core::u32 cubemapFaceIndex(CubemapFace face) noexcept {
        switch (face) {
            case CubemapFace::PositiveX:
                return 0;
            case CubemapFace::NegativeX:
                return 1;
            case CubemapFace::PositiveY:
                return 2;
            case CubemapFace::NegativeY:
                return 3;
            case CubemapFace::PositiveZ:
                return 4;
            case CubemapFace::NegativeZ:
                return 5;
        }
        return 0;
    }

    [[nodiscard]] constexpr CubemapFace cubemapFaceFromIndex(core::u32 index) noexcept {
        switch (index) {
            case 0:
                return CubemapFace::PositiveX;
            case 1:
                return CubemapFace::NegativeX;
            case 2:
                return CubemapFace::PositiveY;
            case 3:
                return CubemapFace::NegativeY;
            case 4:
                return CubemapFace::PositiveZ;
            case 5:
                return CubemapFace::NegativeZ;
            default:
                return CubemapFace::PositiveX;
        }
    }

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_IBL_CUBEMAP_FACE_HPP
