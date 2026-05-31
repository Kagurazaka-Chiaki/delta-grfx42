#ifndef DELTA_GRFX_RENDER_PASS_SKYBOX_PASS_HPP
#define DELTA_GRFX_RENDER_PASS_SKYBOX_PASS_HPP

#include "render/graph/resource.hpp"
#include "render/ibl/prepared_ibl_environment.hpp"

#include <array>
#include <span>

namespace delta::grfx::render {
    class RenderView;
    class SkyboxDraw;

    struct SkyboxPassInput {
        PreparedIblEnvironment       prepared_ibl;
        RenderGraphViewportResources viewport_resources;
    };

    // SkyboxPass 表达背景 cubemap 绘制阶段；具体 RHI 提交由 SkyboxDraw 负责。
    class SkyboxPass {
      public:
        void reset() noexcept {
            input_          = {};
            has_submission_ = false;
            usage_count_    = 0;
        }

        void submit(SkyboxPassInput input) noexcept {
            input_          = input;
            has_submission_ = true;
            rebuildResourceUsages();
        }

        void execute(RenderView const &view, SkyboxDraw &skybox_draw);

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
                    .access   = RenderGraphResourceAccess::Write,
                };
            }
            if (input_.viewport_resources.depth.isValid()) {
                resource_usages_[usage_count_++] = {
                    .resource = input_.viewport_resources.depth,
                    .access   = RenderGraphResourceAccess::Read,
                };
            }
        }

        SkyboxPassInput                         input_;
        std::array<RenderGraphResourceUsage, 2> resource_usages_;
        core::usize                             usage_count_    = 0;
        bool                                    has_submission_ = false;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_PASS_SKYBOX_PASS_HPP
