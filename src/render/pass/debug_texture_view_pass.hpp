#ifndef DELTA_GRFX_RENDER_PASS_DEBUG_TEXTURE_VIEW_PASS_HPP
#define DELTA_GRFX_RENDER_PASS_DEBUG_TEXTURE_VIEW_PASS_HPP

#include "render/core/render_submission.hpp"
#include "render/debug/frame_debug_registry.hpp"
#include "render/graph/resource.hpp"

#include <array>
#include <span>

namespace delta::grfx::render {
    class DebugTextureViewDraw;

    struct DebugTextureViewPassInput {
        ResolvedDebugTextureView     texture_view;
        ViewportRect                 viewport;
        RenderGraphResource          selected_resource;
        RenderGraphViewportResources viewport_resources;
    };

    // DebugTextureViewPass 表达 debug resource texture preview 阶段。
    class DebugTextureViewPass {
      public:
        void reset() noexcept {
            input_          = {};
            has_submission_ = false;
            usage_count_    = 0;
        }

        void submit(DebugTextureViewPassInput input) noexcept {
            input_          = input;
            has_submission_ = true;
            rebuildResourceUsages();
        }

        void execute(DebugTextureViewDraw &draw);

        [[nodiscard]] bool hasSubmission() const noexcept {
            return has_submission_;
        }

        [[nodiscard]] std::span<RenderGraphResourceUsage const> resourceUsages() const noexcept {
            return std::span{resource_usages_.data(), usage_count_};
        }

      private:
        void rebuildResourceUsages() noexcept {
            usage_count_ = 0;
            if (input_.selected_resource.isValid()) {
                resource_usages_[usage_count_++] = {
                    .resource = input_.selected_resource,
                    .access   = RenderGraphResourceAccess::Read,
                };
            }
            if (input_.viewport_resources.color.isValid()) {
                resource_usages_[usage_count_++] = {
                    .resource = input_.viewport_resources.color,
                    .access   = RenderGraphResourceAccess::Write,
                };
            }
        }

        DebugTextureViewPassInput               input_;
        std::array<RenderGraphResourceUsage, 2> resource_usages_;
        core::usize                             usage_count_    = 0;
        bool                                    has_submission_ = false;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_PASS_DEBUG_TEXTURE_VIEW_PASS_HPP
