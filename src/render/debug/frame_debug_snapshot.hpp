#ifndef DELTA_GRFX_RENDER_FRAME_DEBUG_SNAPSHOT_HPP
#define DELTA_GRFX_RENDER_FRAME_DEBUG_SNAPSHOT_HPP

#include "core/types.hpp"
#include "render/core/frame_id.hpp"
#include "rhi/format.hpp"

#include <string>
#include <vector>

namespace delta::grfx::render {

    using DebugResourceId = core::u64;

    enum class DebugInspectableResourceKind {
        Texture2D,
        TextureCube,
        Buffer,
    };

    struct DebugInspectableResourceDesc {
        DebugResourceId              id = 0;
        std::string                  name;
        DebugInspectableResourceKind kind   = DebugInspectableResourceKind::Texture2D;
        rhi::TextureFormat           format = rhi::TextureFormat::Unknown;
        core::u32                    width  = 0;
        core::u32                    height = 0;
        core::u32                    layers = 0;
        core::u32                    mips   = 0;
    };

    struct FrameDebugSnapshot {
        FrameId                                   frame_id = 0;
        std::vector<DebugInspectableResourceDesc> resources;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_FRAME_DEBUG_SNAPSHOT_HPP
