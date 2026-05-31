#ifndef DELTA_GRFX_RENDER_RESOURCE_PIPELINE_HPP
#define DELTA_GRFX_RENDER_RESOURCE_PIPELINE_HPP

#include "core/types.hpp"
#include "render/resource/shader.hpp"

namespace delta::grfx::render {

    // GraphicsPipelineHandle 是 render 语义层的 pipeline 标识，不直接代表 OpenGL program 或 Vulkan pipeline。
    struct GraphicsPipelineHandle {
        core::u32 id = 0;

        [[nodiscard]] bool isValid() const noexcept {
            return id != 0;
        }
    };

    // GraphicsPipelineDesc 描述 render 语义 pipeline 的 shader 组合与固定状态入口，后端创建参数由 RHI 层转换。
    struct GraphicsPipelineDesc {
        ShaderModuleHandle vertex_shader;
        ShaderModuleHandle fragment_shader;
        bool               depth_test_enabled = false;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_RESOURCE_PIPELINE_HPP
