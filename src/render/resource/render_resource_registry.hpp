#ifndef DELTA_GRFX_RENDER_RESOURCE_RENDER_RESOURCE_REGISTRY_HPP
#define DELTA_GRFX_RENDER_RESOURCE_RENDER_RESOURCE_REGISTRY_HPP

#include "core/types.hpp"
#include "render/resource/material.hpp"
#include "render/resource/pipeline.hpp"
#include "render/resource/shader.hpp"

#include <unordered_map>

namespace delta::grfx::render {

    // RenderResourceRegistry 管理 render 语义资源的 handle、描述数据和跨资源引用校验。
    // 它不拥有后端 GPU 对象，后续 backend cache 会从这里消费稳定的语义资源。
    class RenderResourceRegistry {
      public:
        void clear() noexcept;

        [[nodiscard]] ShaderModuleHandle     createShaderModule(ShaderModuleDesc const &desc);
        [[nodiscard]] GraphicsPipelineHandle createGraphicsPipeline(GraphicsPipelineDesc const &desc);
        [[nodiscard]] MaterialHandle         createMaterial(MaterialDesc const &desc);

      private:
        std::unordered_map<core::u32, ShaderModuleDesc>     shader_modules_;
        std::unordered_map<core::u32, GraphicsPipelineDesc> graphics_pipelines_;
        std::unordered_map<core::u32, MaterialDesc>         materials_;
        core::u32                                           next_resource_id_ = 1;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_RESOURCE_RENDER_RESOURCE_REGISTRY_HPP
