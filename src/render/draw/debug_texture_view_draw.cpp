#include "render/draw/debug_texture_view_draw.hpp"

#include "asset/asset_server.hpp"
#include "core/result.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "render/core/render_submission.hpp"
#include "render/debug/debug_texture_view_request.hpp"
#include "render/debug/frame_debug_registry.hpp"
#include "rhi/dynamic_vertex_buffer.hpp"
#include "rhi/graphics_pipeline.hpp"
#include "rhi/texture.hpp"
#include "rhi/types.hpp"

#include <algorithm>
#include <utility>

namespace delta::grfx::render {
    namespace {

        inline constexpr char const *kDebugTextureViewVertexShaderUri   = "shader://debug_texture_view.vert.glsl";
        inline constexpr char const *kDebugTextureViewFragmentShaderUri = "shader://debug_texture_view.frag.glsl";

        [[nodiscard]] int textureViewModeToShader(DebugTextureViewMode mode) noexcept {
            switch (mode) {
                case DebugTextureViewMode::Rgb:
                    return 0;
                case DebugTextureViewMode::LinearToSrgb:
                    return 1;
                case DebugTextureViewMode::Depth:
                    return 2;
            }
            return 0;
        }

        [[nodiscard]] int textureViewSourceKindToShader(DebugInspectableResourceKind kind) noexcept {
            switch (kind) {
                case DebugInspectableResourceKind::Texture2D:
                    return 0;
                case DebugInspectableResourceKind::TextureCube:
                    return 1;
                case DebugInspectableResourceKind::Buffer:
                    break;
            }
            return 0;
        }

        [[nodiscard]] int cubemapFaceToShader(CubemapFace face) noexcept {
            return static_cast<int>(cubemapFaceIndex(face));
        }

        [[nodiscard]] math::Vec4 previewRectNdc(ViewportRect viewport) noexcept {
            math::Scalar const width  = static_cast<math::Scalar>(std::max(viewport.width, 1));
            math::Scalar const height = static_cast<math::Scalar>(std::max(viewport.height, 1));
            math::Scalar const side   = std::max(math::minimum(width, height) * 0.35F, 1.0F);
            math::Scalar const margin = std::max(math::minimum(width, height) * 0.03F, 8.0F);

            math::Scalar const left   = width - margin - side;
            math::Scalar const right  = width - margin;
            math::Scalar const bottom = height - margin - side;
            math::Scalar const top    = height - margin;

            return {
                left / width * 2.0F - 1.0F,
                bottom / height * 2.0F - 1.0F,
                right / width * 2.0F - 1.0F,
                top / height * 2.0F - 1.0F,
            };
        }

    } // namespace

    DebugTextureViewDraw::~DebugTextureViewDraw() {
        shutdown();
    }

    core::Status DebugTextureViewDraw::initialize(asset::AssetServer const &asset_server) {
        if (pipeline_.isValid()) {
            return {};
        }

        asset::AssetTextLoadResult vertex_source = asset_server.loadTextAsset(kDebugTextureViewVertexShaderUri);
        if (!core::ok(vertex_source)) {
            return core::fail(vertex_source.error());
        }

        asset::AssetTextLoadResult fragment_source = asset_server.loadTextAsset(kDebugTextureViewFragmentShaderUri);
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

    void DebugTextureViewDraw::shutdown() {
        preview_texture_.destroy();
        pipeline_.destroy();
    }

    void DebugTextureViewDraw::draw(ResolvedDebugTextureView const &texture_view, ViewportRect viewport) {
        if (!pipeline_.isValid()) {
            return;
        }

        if (texture_view.desc.kind == DebugInspectableResourceKind::Texture2D) {
            if (!ensurePreviewTexture(texture_view.resource.texture)) {
                return;
            }
            if (!preview_texture_.copyFrom(texture_view.resource.texture)) {
                return;
            }
        } else if (texture_view.desc.kind != DebugInspectableResourceKind::TextureCube || !texture_view.resource.texture_cube.isValid()) {
            return;
        }

        pipeline_.bind();
        if (texture_view.desc.kind == DebugInspectableResourceKind::Texture2D) {
            rhi::Texture2DView const preview = preview_texture_.view();
            preview.bindToSlot(0);
        } else {
            texture_view.resource.texture_cube.bindToSlot(1);
        }
        pipeline_.setInt("u_texture_2d", 0);
        pipeline_.setInt("u_texture_cube", 1);
        pipeline_.setInt("u_mode", textureViewModeToShader(texture_view.mode));
        pipeline_.setInt("u_source_kind", textureViewSourceKindToShader(texture_view.desc.kind));
        pipeline_.setInt("u_cube_face", cubemapFaceToShader(texture_view.face));
        pipeline_.setInt("u_mip", static_cast<int>(texture_view.mip));
        pipeline_.setVec4("u_rect_ndc", previewRectNdc(viewport));
        rhi::drawProcedural(rhi::PrimitiveTopology::TriangleList, 6);
        pipeline_.unbind();
    }

    bool DebugTextureViewDraw::ensurePreviewTexture(rhi::Texture2DView source) {
        if (!source.isValid()) {
            return false;
        }
        if (preview_texture_.isValid() && preview_texture_.extent().width == source.extent.width &&
            preview_texture_.extent().height == source.extent.height && preview_texture_.format() == source.format) {
            return true;
        }

        return core::ok(preview_texture_.create(
            {
                .width           = source.extent.width,
                .height          = source.extent.height,
                .format          = source.format,
                .pixels          = nullptr,
                .additional_mips = {},
                .generate_mips   = false,
            }
        ));
    }

} // namespace delta::grfx::render
