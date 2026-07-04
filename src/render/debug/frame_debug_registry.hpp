#ifndef DELTA_GRFX_RENDER_FRAME_DEBUG_REGISTRY_HPP
#define DELTA_GRFX_RENDER_FRAME_DEBUG_REGISTRY_HPP

#include "render/debug/debug_texture_view_request.hpp"
#include "render/debug/frame_debug_snapshot.hpp"
#include "rhi/texture.hpp"

#include <optional>
#include <unordered_map>

namespace delta::grfx::render {

    struct DebugTextureResourceRef {
        rhi::Texture2DView   texture;
        rhi::TextureCubeView texture_cube;
    };

    struct ResolvedDebugTextureView {
        DebugInspectableResourceDesc desc;
        DebugTextureResourceRef      resource;
        DebugTextureViewMode         mode  = DebugTextureViewMode::Rgb;
        core::u32                    mip   = 0;
        core::u32                    layer = 0;
        CubemapFace                  face  = CubemapFace::PositiveX;
    };

    class FrameDebugRegistry {
      public:
        void                                                  beginFrame(FrameId frame_id);
        [[nodiscard]] DebugResourceId                         registerResource(DebugInspectableResourceDesc desc);
        [[nodiscard]] DebugResourceId                         registerTextureResource(DebugInspectableResourceDesc desc, DebugTextureResourceRef ref);
        [[nodiscard]] std::optional<ResolvedDebugTextureView> resolveTextureView(DebugTextureViewRequest const &request) const;
        [[nodiscard]] FrameDebugSnapshot                      snapshot() const;

      private:
        FrameDebugSnapshot                                           snapshot_;
        std::unordered_map<DebugResourceId, DebugTextureResourceRef> texture_resources_;
        DebugResourceId                                              next_resource_id_ = 1;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_FRAME_DEBUG_REGISTRY_HPP
