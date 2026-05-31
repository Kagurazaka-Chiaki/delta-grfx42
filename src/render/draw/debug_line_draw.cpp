#include "render/draw/debug_line_draw.hpp"

#include "asset/asset_server.hpp"
#include "core/result.hpp"
#include "core/types.hpp"
#include "math/matrix.hpp"
#include "math/vector.hpp"
#include "render/core/debug_options.hpp"
#include "render/debug/line.hpp"
#include "render/view/render_view.hpp"
#include "rhi/dynamic_vertex_buffer.hpp"
#include "rhi/graphics_pipeline.hpp"

#include <cstddef>
#include <span>
#include <utility>

namespace delta::grfx::render {
    namespace {

        inline constexpr char const *kDebugLineVertexShaderUri   = "shader://debug_line.vert.glsl";
        inline constexpr char const *kDebugLineFragmentShaderUri = "shader://debug_line.frag.glsl";

    } // namespace

    DebugLineDraw::~DebugLineDraw() {
        shutdown();
    }

    core::Status DebugLineDraw::initialize(asset::AssetServer const &asset_server) {
        if (always_visible_pipeline_.isValid() && depth_tested_pipeline_.isValid() && vertex_buffer_.isValid()) {
            return {};
        }

        core::Status pipeline_status = createPipelines(asset_server);
        if (!core::ok(pipeline_status)) {
            shutdown();
            return core::fail(std::move(pipeline_status.error()));
        }

        core::Status buffer_status = createVertexBuffer();
        if (!core::ok(buffer_status)) {
            shutdown();
            return core::fail(std::move(buffer_status.error()));
        }

        return {};
    }

    void DebugLineDraw::shutdown() {
        vertex_buffer_.destroy();
        vertices_.clear();
        depth_tested_pipeline_.destroy();
        always_visible_pipeline_.destroy();
    }

    void DebugLineDraw::draw(
        RenderView const              &view,
        std::span<DebugLineItem const> lines,
        DebugOverlayDepthMode          depth_mode
    ) {
        if (lines.empty() || !vertex_buffer_.isValid()) {
            return;
        }

        rhi::GraphicsPipeline &pipeline = pipelineFor(depth_mode);
        if (!pipeline.isValid()) {
            return;
        }

        vertices_.clear();
        vertices_.reserve(lines.size() * 2U);
        for (DebugLineItem const &line: lines) {
            math::Vec4 const line_color = color::toVec4(line.color);
            vertices_.push_back(DebugLineVertex{.position = line.segment.a.coords, .color = line_color});
            vertices_.push_back(DebugLineVertex{.position = line.segment.b.coords, .color = line_color});
        }

        if (!vertex_buffer_.update(
                vertices_.data(),
                vertices_.size() * sizeof(DebugLineVertex),
                vertices_.size()
            )) {
            return;
        }

        pipeline.bind();
        pipeline.setMat4("u_view_projection", view.viewProjection());
        vertex_buffer_.draw(rhi::PrimitiveTopology::LineList);
        pipeline.unbind();
    }

    core::Status DebugLineDraw::createPipelines(asset::AssetServer const &asset_server) {
        asset::AssetTextLoadResult vertex_source = asset_server.loadTextAsset(kDebugLineVertexShaderUri);
        if (!core::ok(vertex_source)) {
            return core::fail(vertex_source.error());
        }

        asset::AssetTextLoadResult fragment_source = asset_server.loadTextAsset(kDebugLineFragmentShaderUri);
        if (!core::ok(fragment_source)) {
            return core::fail(fragment_source.error());
        }

        core::Status always_visible_status = always_visible_pipeline_.create(
            {
                .vertex_source   = vertex_source->text.c_str(),
                .fragment_source = fragment_source->text.c_str(),
                .topology        = rhi::PrimitiveTopology::LineList,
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
                .topology        = rhi::PrimitiveTopology::LineList,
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

    core::Status DebugLineDraw::createVertexBuffer() {
        static constexpr rhi::VertexAttributeDesc kVertexAttributes[]{
            {
             .location = 0,
             .format   = rhi::VertexFormat::Float3,
             .offset   = offsetof(DebugLineVertex, position),
             },
            {
             .location = 1,
             .format   = rhi::VertexFormat::Float4,
             .offset   = offsetof(DebugLineVertex,    color),
             },
        };

        return vertex_buffer_.create(
            {
                .vertex_stride     = sizeof(DebugLineVertex),
                .vertex_attributes = kVertexAttributes,
            }
        );
    }

    rhi::GraphicsPipeline &DebugLineDraw::pipelineFor(DebugOverlayDepthMode depth_mode) noexcept {
        if (depth_mode == DebugOverlayDepthMode::DepthTested) {
            return depth_tested_pipeline_;
        }
        return always_visible_pipeline_;
    }

} // namespace delta::grfx::render
