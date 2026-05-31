#include "render/core/render_submission.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::render {
    namespace {

        TEST_CASE("RenderSubmission carries immutable frame and viewport inputs") {
            RenderSubmission submission;
            submission.frame_id = 42;
            submission.viewport_requests.push_back(RenderViewportRequest{
                .viewport_name = "main",
                .viewport      = {.x = 0, .y = 0, .width = 640, .height = 480},
                .view          = RenderView{RenderViewDesc{}},
            });
            submission.debug_texture_view_request = DebugTextureViewRequest{
                .resource_id = 11,
                .mode        = DebugTextureViewMode::LinearToSrgb,
                .mip         = 2,
                .layer       = 3,
                .face        = CubemapFace::NegativeZ,
            };

            CHECK(submission.frame_id == 42);
            CHECK(submission.viewport_requests.size() == 1U);
            CHECK(submission.viewport_requests[0].viewport_name == "main");
            CHECK(submission.viewport_requests[0].viewport.width == 640);
            CHECK(submission.viewport_requests[0].viewport.height == 480);
            CHECK(submission.debug_texture_view_request.has_value());
            if (!submission.debug_texture_view_request.has_value()) {
                return;
            }
            CHECK(submission.debug_texture_view_request->resource_id == 11);
            CHECK(submission.debug_texture_view_request->mode == DebugTextureViewMode::LinearToSrgb);
            CHECK(submission.debug_texture_view_request->mip == 2);
            CHECK(submission.debug_texture_view_request->layer == 3);
            CHECK(submission.debug_texture_view_request->face == CubemapFace::NegativeZ);
        }

    } // namespace
} // namespace delta::grfx::render
