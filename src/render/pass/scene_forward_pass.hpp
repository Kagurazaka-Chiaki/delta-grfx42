#ifndef DELTA_GRFX_RENDER_PASS_SCENE_FORWARD_PASS_HPP
#define DELTA_GRFX_RENDER_PASS_SCENE_FORWARD_PASS_HPP

#include "render/core/render_environment.hpp"
#include "render/graph/resource.hpp"
#include "render/ibl/prepared_ibl_environment.hpp"
#include "render/item/light_item.hpp"
#include "render/item/static_mesh_item.hpp"

#include <array>
#include <span>

namespace delta::grfx::render {
    class RenderView;
    class StaticMeshDraw;
    struct StaticMeshDrawResources;

    struct SceneForwardPassInput {
        std::span<StaticMeshRenderItem const> static_meshes;
        std::span<DirectionalLightItem const> directional_lights;
        std::span<PointLightItem const>       point_lights;
        RenderEnvironment                     environment;
        PreparedIblEnvironment                prepared_ibl;
        RenderGraphViewportResources          viewport_resources;
    };

    // SceneForwardPass 表达主场景 forward 阶段；draw 负责对象提交和 pipeline 选择。
    class SceneForwardPass {
      public:
        void reset() noexcept {
            input_          = {};
            has_submission_ = false;
            usage_count_    = 0;
        }

        void submit(SceneForwardPassInput input) noexcept {
            input_          = input;
            has_submission_ = true;
            rebuildResourceUsages();
        }

        void execute(
            RenderView const       &view,
            StaticMeshDraw         &static_mesh_draw,
            StaticMeshDrawResources static_mesh_resources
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
                    .access   = RenderGraphResourceAccess::Write,
                };
            }
            if (input_.viewport_resources.depth.isValid()) {
                resource_usages_[usage_count_++] = {
                    .resource = input_.viewport_resources.depth,
                    .access   = RenderGraphResourceAccess::Write,
                };
            }
        }

        SceneForwardPassInput                   input_;
        std::array<RenderGraphResourceUsage, 2> resource_usages_;
        core::usize                             usage_count_    = 0;
        bool                                    has_submission_ = false;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_PASS_SCENE_FORWARD_PASS_HPP
