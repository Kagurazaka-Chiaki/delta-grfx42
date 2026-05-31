#include "render/draw/debug_grid_draw.hpp"

#include "asset/asset_server.hpp"
#include "core/result.hpp"
#include "core/types.hpp"
#include "render/core/debug_options.hpp"
#include "render/view/render_view.hpp"
#include "rhi/dynamic_vertex_buffer.hpp"
#include "rhi/graphics_pipeline.hpp"

#include <utility>

namespace delta::grfx::render {
    namespace {

        inline constexpr char const *kDebugGridVertexShaderUri   = "shader://debug_grid.vert.glsl";
        inline constexpr char const *kDebugGridFragmentShaderUri = "shader://debug_grid.frag.glsl";

    } // namespace

    DebugGridDraw::~DebugGridDraw() {
        shutdown();
    }

    core::Status DebugGridDraw::initialize(asset::AssetServer const &asset_server) {
        if (always_visible_pipeline_.isValid() && depth_tested_pipeline_.isValid()) {
            return {};
        }

        core::Status pipeline_status = createPipelines(asset_server);
        if (!core::ok(pipeline_status)) {
            shutdown();
            return core::fail(std::move(pipeline_status.error()));
        }

        return {};
    }

    void DebugGridDraw::shutdown() {
        depth_tested_pipeline_.destroy();
        always_visible_pipeline_.destroy();
    }

    void DebugGridDraw::draw(RenderView const &view, DebugOverlayDepthMode depth_mode) {
        rhi::GraphicsPipeline &pipeline = pipelineFor(depth_mode);
        if (!pipeline.isValid()) {
            return;
        }

        pipeline.bind();
        pipeline.setMat4("u_view_projection", view.viewProjection());
        rhi::drawProcedural(rhi::PrimitiveTopology::TriangleList, 3);
        pipeline.unbind();
    }

    core::Status DebugGridDraw::createPipelines(asset::AssetServer const &asset_server) {
        asset::AssetTextLoadResult vertex_source = asset_server.loadTextAsset(kDebugGridVertexShaderUri);
        if (!core::ok(vertex_source)) {
            return core::fail(vertex_source.error());
        }

        asset::AssetTextLoadResult fragment_source = asset_server.loadTextAsset(kDebugGridFragmentShaderUri);
        if (!core::ok(fragment_source)) {
            return core::fail(fragment_source.error());
        }

        core::Status always_visible_status = always_visible_pipeline_.create(
            {
                .vertex_source   = vertex_source->text.c_str(),
                .fragment_source = fragment_source->text.c_str(),
                .topology        = rhi::PrimitiveTopology::TriangleList,
                .depth_state     = {
                                    .test_enabled  = false,
                                    .write_enabled = false,
                                    .compare_op    = rhi::DepthCompareOp::Always,
                                    },
                .raster_state = {},
        }
        );
        if (!core::ok(always_visible_status)) {
            return core::fail(std::move(always_visible_status.error()));
        }

        core::Status depth_tested_status = depth_tested_pipeline_.create(
            {
                .vertex_source   = vertex_source->text.c_str(),
                .fragment_source = fragment_source->text.c_str(),
                .topology        = rhi::PrimitiveTopology::TriangleList,
                .depth_state     = {
                                    .test_enabled  = true,
                                    .write_enabled = false,
                                    .compare_op    = rhi::DepthCompareOp::Less,
                                    },
                .raster_state = {},
        }
        );
        if (!core::ok(depth_tested_status)) {
            return core::fail(std::move(depth_tested_status.error()));
        }

        return {};
    }

    rhi::GraphicsPipeline &DebugGridDraw::pipelineFor(DebugOverlayDepthMode depth_mode) noexcept {
        if (depth_mode == DebugOverlayDepthMode::DepthTested) {
            return depth_tested_pipeline_;
        }
        return always_visible_pipeline_;
    }

} // namespace delta::grfx::render
