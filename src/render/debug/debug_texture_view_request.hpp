#ifndef DELTA_GRFX_RENDER_DEBUG_TEXTURE_VIEW_REQUEST_HPP
#define DELTA_GRFX_RENDER_DEBUG_TEXTURE_VIEW_REQUEST_HPP

#include "core/types.hpp"
#include "render/debug/frame_debug_snapshot.hpp"
#include "render/ibl/cubemap_face.hpp"

#include <string>

namespace delta::grfx::render {

    enum class DebugTextureViewMode {
        Rgb,
        LinearToSrgb,
        Depth,
    };

    struct DebugTextureViewRequest {
        DebugResourceId      resource_id = 0;
        DebugTextureViewMode mode        = DebugTextureViewMode::Rgb;
        core::u32            mip         = 0;
        core::u32            layer       = 0;
        CubemapFace          face        = CubemapFace::PositiveX;
        std::string          resource_name;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_DEBUG_TEXTURE_VIEW_REQUEST_HPP
