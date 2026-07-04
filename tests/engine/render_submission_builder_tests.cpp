#include "render/core/debug_options.hpp"
#include "render/core/render_submission.hpp"
#include "render/extract/render_submission_builder.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <span>

#include "feature/camera/world_camera.hpp"

namespace delta::grfx::render {
    namespace {

        TEST_CASE("RenderSubmissionBuilder preserves frame id and prepares viewport views") {
            scene::World world;
            (void) scene::ensureMainCamera(world);

            render::RenderViewportRequest const request{
                .viewport_name = "Viewport",
                .viewport      = {.x = 0, .y = 0, .width = 1280, .height = 720},
            };

            render::RenderDebugOptions debug_options;
            debug_options.static_mesh_raster = render::StaticMeshRasterMode::Wireframe;
            render::RenderOverlayOptions overlay_options;
            overlay_options.show_ground_grid = true;
            render::DebugTextureViewRequest debug_texture_view_request;
            debug_texture_view_request.resource_id = 7;
            debug_texture_view_request.mode        = render::DebugTextureViewMode::Depth;
            debug_texture_view_request.mip         = 1;
            debug_texture_view_request.layer       = 2;
            debug_texture_view_request.face        = render::CubemapFace::PositiveZ;

            RenderSubmissionBuildDesc const desc{
                .frame_id                   = 9,
                .world                      = world,
                .viewport_requests          = std::span{&request, 1U},
                .debug_options              = debug_options,
                .overlay_options            = overlay_options,
                .debug_texture_view_request = debug_texture_view_request,
            };

            RenderSubmissionBuilder const  builder;
            render::RenderSubmission const submission = builder.build(desc);

            CHECK(submission.frame_id == 9);
            CHECK(submission.viewport_requests.size() == 1U);
            CHECK(submission.viewport_requests[0].viewport_name == "Viewport");
            CHECK(submission.viewport_requests[0].viewport.width == 1280);
            CHECK(submission.viewport_requests[0].viewport.height == 720);
            CHECK(submission.debug_options.static_mesh_raster == render::StaticMeshRasterMode::Wireframe);
            CHECK(submission.overlay_options.show_ground_grid);
            CHECK(submission.debug_texture_view_request.has_value());
            if (!submission.debug_texture_view_request.has_value()) {
                return;
            }
            CHECK(submission.debug_texture_view_request->resource_id == 7);
            CHECK(submission.debug_texture_view_request->mode == render::DebugTextureViewMode::Depth);
            CHECK(submission.debug_texture_view_request->mip == 1);
            CHECK(submission.debug_texture_view_request->layer == 2);
            CHECK(submission.debug_texture_view_request->face == render::CubemapFace::PositiveZ);
        }

    } // namespace
} // namespace delta::grfx::render
