#ifndef DELTA_GRFX_RENDER_SERVER_VIEWPORT_GRAPH_BUILDER_HPP
#define DELTA_GRFX_RENDER_SERVER_VIEWPORT_GRAPH_BUILDER_HPP

#include "render/core/debug_options.hpp"
#include "render/core/prepared_render_frame.hpp"
#include "render/core/render_frame_data.hpp"
#include "render/core/render_submission.hpp"
#include "render/debug/debug_texture_view_request.hpp"
#include "render/debug/frame_debug_registry.hpp"
#include "render/debug/line.hpp"
#include "render/graph/resource.hpp"

#include <span>

namespace delta::grfx::render {
    class RenderGraph;

    struct ViewportGraphBuildDesc {
        RenderFrameData const         &frame_data;
        RenderOverlayOptions           overlay_options;
        DebugTextureViewRequest const *debug_texture_view_request = nullptr;
        PreparedRenderFrame const     &prepared_frame;
        RenderGraphViewportResources   viewport_resources;
        ViewportRect                   viewport;
        std::span<DebugLineItem const> debug_lines;
        FrameDebugRegistry const      &debug_registry;
    };

    void submitViewportGraph(RenderGraph &graph, ViewportGraphBuildDesc const &desc);

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_SERVER_VIEWPORT_GRAPH_BUILDER_HPP
