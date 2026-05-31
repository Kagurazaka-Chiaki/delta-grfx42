#ifndef DELTA_GRFX_RENDER_SUBMISSION_HPP
#define DELTA_GRFX_RENDER_SUBMISSION_HPP

#include "render/core/debug_options.hpp"
#include "render/core/frame_id.hpp"
#include "render/core/render_frame_data.hpp"
#include "render/debug/debug_texture_view_request.hpp"
#include "render/view/render_view.hpp"
#include "render/view/view_builder.hpp"

#include <optional>
#include <string>
#include <vector>

namespace delta::grfx::render {

    struct RenderViewportRequest {
        std::string  viewport_name;
        ViewportRect viewport;
        RenderView   view{RenderViewDesc{}};
    };

    // RenderSubmission 是 main/editor 侧提交给 render side 的不可变帧包。
    // 它不携带 World、Entity、Component 或后端 GPU handle。
    struct RenderSubmission {
        FrameId                                frame_id = 0;
        RenderFrameData                        frame_data;
        std::vector<RenderViewportRequest>     viewport_requests;
        RenderDebugOptions                     debug_options;
        RenderOverlayOptions                   overlay_options;
        std::optional<DebugTextureViewRequest> debug_texture_view_request;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_SUBMISSION_HPP
