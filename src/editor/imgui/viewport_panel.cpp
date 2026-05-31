#include "editor/imgui/viewport_panel.hpp"

#include "editor/imgui/widgets/viewport_header.hpp"
#include "editor/viewport/viewport_options.hpp"
#include "editor/viewport/viewport_panel.hpp"
#include "render/server/render_server.hpp"

#include <imgui.h>

#include <algorithm>

#include "coordinate/canvas.hpp"

namespace delta::grfx::editor::imgui {
    namespace {

        struct RenderArea {
            ImVec2 display_size;
            ImVec2 display_offset;
            int    render_width  = 1;
            int    render_height = 1;
        };

        int renderTargetExtent(float value) {
            return std::max(1, static_cast<int>(value));
        }

        [[nodiscard]] ImVec2 fitDisplaySize(ImVec2 available_size, float target_aspect) {
            available_size.x = std::max(1.0F, available_size.x);
            available_size.y = std::max(1.0F, available_size.y);

            if (target_aspect <= 0.0F) {
                return available_size;
            }

            ImVec2      render_size{available_size.x, available_size.y};
            float const available_aspect = available_size.x / available_size.y;
            if (available_aspect > target_aspect) {
                render_size.x = available_size.y * target_aspect;
            } else {
                render_size.y = available_size.x / target_aspect;
            }

            return ImVec2{
                std::max(1.0F, render_size.x),
                std::max(1.0F, render_size.y),
            };
        }

        [[nodiscard]] ImVec2 centeredOffset(ImVec2 available_size, ImVec2 display_size) {
            return ImVec2{
                std::max(0.0F, (available_size.x - display_size.x) * 0.5F),
                std::max(0.0F, (available_size.y - display_size.y) * 0.5F),
            };
        }

        [[nodiscard]] RenderArea renderAreaFor(
            ImVec2                           available_size,
            viewport::ViewportAspectMode     aspect_mode,
            viewport::ViewportResolutionMode resolution_mode
        ) {
            available_size.x = std::max(1.0F, available_size.x);
            available_size.y = std::max(1.0F, available_size.y);

            viewport::ViewportResolutionExtent const fixed_resolution =
                viewport::viewportResolutionExtent(resolution_mode);
            if (fixed_resolution.width > 0 && fixed_resolution.height > 0) {
                float const fixed_aspect =
                    static_cast<float>(fixed_resolution.width) / static_cast<float>(fixed_resolution.height);
                ImVec2 const display_size = fitDisplaySize(available_size, fixed_aspect);
                return RenderArea{
                    .display_size   = display_size,
                    .display_offset = centeredOffset(available_size, display_size),
                    .render_width   = fixed_resolution.width,
                    .render_height  = fixed_resolution.height,
                };
            }

            ImVec2 const display_size =
                fitDisplaySize(available_size, viewport::viewportAspectRatio(aspect_mode));
            return RenderArea{
                .display_size   = display_size,
                .display_offset = centeredOffset(available_size, display_size),
                .render_width   = renderTargetExtent(display_size.x),
                .render_height  = renderTargetExtent(display_size.y),
            };
        }

    } // namespace

    ViewportPanel::ViewportPanel(ViewportPanelConfig config)
        : config_(config) {
    }

    viewport::ViewportPanelState ViewportPanel::draw(render::RenderServer &renderer) {
        viewport::ViewportPanelState state{};
        state.viewport_name        = config_.window_name != nullptr ? config_.window_name : "";
        state.camera_input_enabled = config_.camera_input_enabled;
        state.camera_rig_mode      = camera_rig_mode_;

        ImGui::Begin(config_.window_name);

        state.reset_camera_requested = drawHeader();

        ImVec2 const     available_size = ImGui::GetContentRegionAvail();
        RenderArea const render_area    = renderAreaFor(available_size, aspect_mode_, resolution_mode_);
        int const        width          = render_area.render_width;
        int const        height         = render_area.render_height;
        int const        display_width  = renderTargetExtent(render_area.display_size.x);
        int const        display_height = renderTargetExtent(render_area.display_size.y);
        viewport_width_                 = width;
        viewport_height_                = height;
        state.render_width              = width;
        state.render_height             = height;
        state.display_width             = display_width;
        state.display_height            = display_height;

        ImVec2 const content_min = ImGui::GetCursorScreenPos();
        ImVec2 const content_size{
            std::max(1.0F, available_size.x),
            std::max(1.0F, available_size.y),
        };
        ImVec2 const content_max{
            content_min.x + content_size.x,
            content_min.y + content_size.y,
        };
        ImGui::GetWindowDrawList()->AddRectFilled(content_min, content_max, ImGui::GetColorU32(ImGuiCol_FrameBg));

        render::ViewportRenderTargetDesc const target_desc{
            .viewport_name = config_.window_name,
            .width         = width,
            .height        = height,
        };
        render::ViewportRenderResult const target_result = renderer.prepareViewportRenderTarget(target_desc);
        state.render_target_available                    = target_result.available;

        if (target_result.available) {
            coordinate::UvRect const viewport_uv =
                coordinate::fullTextureUvRect<coordinate::CanvasBottomLeftSpace, coordinate::CanvasTopLeftSpace>();
            ImTextureID const texture_id = static_cast<ImTextureID>(target_result.texture_id);
            ImVec2 const      image_min{
                content_min.x + render_area.display_offset.x,
                content_min.y + render_area.display_offset.y,
            };
            ImVec2 const image_max{
                image_min.x + static_cast<float>(display_width),
                image_min.y + static_cast<float>(display_height),
            };
            state.image_min_x = image_min.x;
            state.image_min_y = image_min.y;
            state.image_max_x = image_max.x;
            state.image_max_y = image_max.y;
            ImGui::SetCursorScreenPos(image_min);
            ImGui::Image(
                texture_id,
                ImVec2{static_cast<float>(display_width), static_cast<float>(display_height)},
                ImVec2{viewport_uv.minimum.x, viewport_uv.minimum.y},
                ImVec2{viewport_uv.maximum.x, viewport_uv.maximum.y}
            );
            state.image_hovered = ImGui::IsItemHovered();
            ImGui::SetCursorScreenPos(content_max);
            ImGui::Dummy(ImVec2{0.0F, 0.0F});
        } else {
            ImGui::TextUnformatted("Viewport unavailable");
        }

        ImGui::End();
        return state;
    }

    int ViewportPanel::width() const {
        return viewport_width_;
    }

    int ViewportPanel::height() const {
        return viewport_height_;
    }

    bool ViewportPanel::drawHeader() {
        ViewportHeaderResult const header_result = viewport_header_.draw(
            ViewportHeaderDesc{
                .aspect_mode          = &aspect_mode_,
                .resolution_mode      = &resolution_mode_,
                .camera_rig_mode      = config_.camera_input_enabled ? &camera_rig_mode_ : nullptr,
                .render_target_width  = viewport_width_,
                .render_target_height = viewport_height_,
                .reset_camera_enabled = config_.reset_camera_enabled,
            }
        );

        return config_.reset_camera_enabled && header_result.reset_camera_requested;
    }

} // namespace delta::grfx::editor::imgui
