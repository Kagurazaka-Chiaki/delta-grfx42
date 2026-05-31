#include "render/extract/render_submission_builder.hpp"

#include "render/extract/render_extraction.hpp"
#include "render/extract/view_extraction.hpp"
#include "render/view/view_builder.hpp"
#include "scene/world.hpp"

#include <utility>

namespace delta::grfx::render {

    RenderSubmission RenderSubmissionBuilder::build(RenderSubmissionBuildDesc const &desc) const {
        RenderSubmission submission;
        submission.frame_id                   = desc.frame_id;
        submission.debug_options              = desc.debug_options;
        submission.overlay_options            = desc.overlay_options;
        submission.debug_texture_view_request = desc.debug_texture_view_request;

        submission.frame_data = extractRenderFrameData(desc.world);

        ViewBuilder const view_builder;
        submission.viewport_requests.reserve(desc.viewport_requests.size());
        for (RenderViewportRequest const &request: desc.viewport_requests) {
            RenderViewportRequest prepared_request = request;
            prepared_request.view                  = view_builder.build(buildMainRenderViewDesc(desc.world, request.viewport));
            submission.viewport_requests.push_back(std::move(prepared_request));
        }

        return submission;
    }

} // namespace delta::grfx::render
