#ifndef DELTA_GRFX_RENDER_PASS_DEBUG_OVERLAY_PASS_HPP
#define DELTA_GRFX_RENDER_PASS_DEBUG_OVERLAY_PASS_HPP

#include "render/core/debug_options.hpp"
#include "render/debug/line.hpp"
#include "render/graph/resource.hpp"

#include <array>
#include <span>

namespace delta::grfx::render {
    class DebugGridDraw;
    class DebugLineDraw;
    class RenderView;

    struct DebugOverlayPassInput {
        std::span<DebugLineItem const> debug_lines;
        DebugOverlayDepthMode          line_depth_mode   = DebugOverlayDepthMode::AlwaysVisible;
        bool                           draw_ground_grid  = false;
        DebugOverlayDepthMode          ground_grid_depth = DebugOverlayDepthMode::DepthTested;
        RenderGraphViewportResources   viewport_resources;
    };

    // DebugOverlayPass 表达调试覆盖绘制阶段；具体 RHI 提交由 debug draw 负责。
    class DebugOverlayPass {
      public:
        void reset() noexcept {
            input_          = {};
            has_submission_ = false;
            usage_count_    = 0;
        }

        void submit(DebugOverlayPassInput input) noexcept {
            input_          = input;
            has_submission_ = true;
            rebuildResourceUsages();
        }

        void execute(
            RenderView const &view,
            DebugGridDraw    &debug_grid_draw,
            DebugLineDraw    &debug_line_draw
        );

        [[nodiscard]] bool hasSubmission() const noexcept {
            return has_submission_;
        }

        [[nodiscard]] std::span<RenderGraphResourceUsage const> resourceUsages() const noexcept {
            return std::span{resource_usages_.data(), usage_count_};
        }

      private:
        void rebuildResourceUsages() noexcept {
            usage_count_ = 0;
            if (input_.viewport_resources.color.isValid()) {
                resource_usages_[usage_count_++] = {
                    .resource = input_.viewport_resources.color,
                    .access   = RenderGraphResourceAccess::ReadWrite,
                };
            }
            if (input_.viewport_resources.depth.isValid()) {
                resource_usages_[usage_count_++] = {
                    .resource = input_.viewport_resources.depth,
                    .access   = RenderGraphResourceAccess::ReadWrite,
                };
            }
        }

        DebugOverlayPassInput                   input_;
        std::array<RenderGraphResourceUsage, 2> resource_usages_;
        core::usize                             usage_count_    = 0;
        bool                                    has_submission_ = false;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_PASS_DEBUG_OVERLAY_PASS_HPP
