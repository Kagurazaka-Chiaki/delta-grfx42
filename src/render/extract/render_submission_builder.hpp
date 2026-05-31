#ifndef DELTA_GRFX_RENDER_SUBMISSION_BUILDER_HPP
#define DELTA_GRFX_RENDER_SUBMISSION_BUILDER_HPP

#include "render/core/render_submission.hpp"

#include <optional>
#include <span>

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::render {

    struct RenderSubmissionBuildDesc {
        FrameId                                frame_id = 0;
        scene::World const                    &world;
        std::span<RenderViewportRequest const> viewport_requests;
        RenderDebugOptions                     debug_options;
        RenderOverlayOptions                   overlay_options;
        std::optional<DebugTextureViewRequest> debug_texture_view_request;
    };

    // RenderSubmissionBuilder 是 scene -> render 的提交包构建边界。
    // 它可以读取 World 并构建 RenderView；RenderServer 只消费结果。
    class RenderSubmissionBuilder {
      public:
        [[nodiscard]] RenderSubmission build(RenderSubmissionBuildDesc const &desc) const;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_SUBMISSION_BUILDER_HPP
