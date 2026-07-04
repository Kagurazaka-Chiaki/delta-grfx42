#include "render/server/viewport_graph_builder.hpp"

#include "render/graph/render_graph.hpp"

#include <optional>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] RenderGraphResourceKind renderGraphResourceKind(DebugInspectableResourceKind kind) noexcept {
            switch (kind) {
                case DebugInspectableResourceKind::Texture2D:
                    return RenderGraphResourceKind::Texture2D;
                case DebugInspectableResourceKind::TextureCube:
                    return RenderGraphResourceKind::TextureCube;
                case DebugInspectableResourceKind::Buffer:
                    return RenderGraphResourceKind::Buffer;
            }
            return RenderGraphResourceKind::Texture2D;
        }

        [[nodiscard]] RenderGraphResource renderGraphResourceFromDebugDesc(
            DebugInspectableResourceDesc const &desc
        ) {
            return {
                .id         = desc.id,
                .debug_name = desc.name,
                .kind       = renderGraphResourceKind(desc.kind),
                .format     = desc.format,
                .width      = desc.width,
                .height     = desc.height,
                .layers     = desc.layers,
                .mips       = desc.mips,
            };
        }

    } // namespace

    void submitViewportGraph(RenderGraph &graph, ViewportGraphBuildDesc const &desc) {
        graph.submitSkybox({
            .prepared_ibl       = desc.prepared_frame.ibl,
            .viewport_resources = desc.viewport_resources,
        });
        graph.submitSceneForward({
            .static_meshes      = desc.frame_data.static_meshes,
            .directional_lights = desc.frame_data.directional_lights,
            .point_lights       = desc.frame_data.point_lights,
            .environment        = desc.frame_data.environment,
            .prepared_ibl       = desc.prepared_frame.ibl,
            .viewport_resources = desc.viewport_resources,
        });
        if (!desc.debug_lines.empty() || desc.overlay_options.show_ground_grid) {
            graph.submitDebugOverlay({
                .debug_lines        = desc.debug_lines,
                .line_depth_mode    = desc.overlay_options.world_axes_depth,
                .draw_ground_grid   = desc.overlay_options.show_ground_grid,
                .ground_grid_depth  = desc.overlay_options.ground_grid_depth,
                .viewport_resources = desc.viewport_resources,
            });
        }
        if (desc.debug_texture_view_request != nullptr) {
            std::optional<ResolvedDebugTextureView> const debug_texture_view =
                desc.debug_registry.resolveTextureView(*desc.debug_texture_view_request);
            if (debug_texture_view.has_value()) {
                graph.submitDebugTextureView({
                    .texture_view       = *debug_texture_view,
                    .viewport           = desc.viewport,
                    .selected_resource  = renderGraphResourceFromDebugDesc(debug_texture_view->desc),
                    .viewport_resources = desc.viewport_resources,
                });
            }
        }
    }

} // namespace delta::grfx::render
