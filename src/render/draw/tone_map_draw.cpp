#include "render/draw/tone_map_draw.hpp"

#include "asset/asset_server.hpp"
#include "core/result.hpp"
#include "math/vector.hpp"
#include "rhi/dynamic_vertex_buffer.hpp"

namespace delta::grfx::render {
    namespace {

        inline constexpr char const *kToneMapVertexShaderUri   = "shader://tone_map.vert.glsl";
        inline constexpr char const *kToneMapFragmentShaderUri = "shader://tone_map.frag.glsl";

    } // namespace

    ToneMapDraw::~ToneMapDraw() {
        shutdown();
    }

    core::Status ToneMapDraw::initialize(asset::AssetServer const &asset_server) {
        if (pipeline_.isValid()) {
            return {};
        }

        asset::AssetTextLoadResult vertex_source = asset_server.loadTextAsset(kToneMapVertexShaderUri);
        if (!core::ok(vertex_source)) {
            return core::fail(vertex_source.error());
        }

        asset::AssetTextLoadResult fragment_source = asset_server.loadTextAsset(kToneMapFragmentShaderUri);
        if (!core::ok(fragment_source)) {
            return core::fail(fragment_source.error());
        }

        return pipeline_.create(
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
    }

    void ToneMapDraw::shutdown() {
        pipeline_.destroy();
    }

    void ToneMapDraw::draw(rhi::Texture2DView hdr_scene_color, rhi::Extent2D extent, float exposure_stops) {
        if (!pipeline_.isValid() || !hdr_scene_color.isValid() || extent.width <= 0 || extent.height <= 0) {
            return;
        }

        pipeline_.bind();
        hdr_scene_color.bindToSlot(0);
        pipeline_.setInt("u_scene_color", 0);
        pipeline_.setVec4("u_tone_map_params", {exposure_stops, 0.0F, 0.0F, 0.0F});
        rhi::drawProcedural(rhi::PrimitiveTopology::TriangleList, 3);
        pipeline_.unbind();
    }

} // namespace delta::grfx::render
