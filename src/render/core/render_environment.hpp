#ifndef DELTA_GRFX_RENDER_CORE_RENDER_ENVIRONMENT_HPP
#define DELTA_GRFX_RENDER_CORE_RENDER_ENVIRONMENT_HPP

#include "math/vector.hpp"

namespace delta::grfx::render {

    // RenderEnvironment 描述一帧渲染使用的环境光参数；没有场景环境对象时默认不贡献环境光。
    struct RenderEnvironment {
        math::Vec3 sky_color          = {0.0F, 0.0F, 0.0F};
        math::Vec3 ground_color       = {0.0F, 0.0F, 0.0F};
        float      diffuse_intensity  = 0.0F;
        float      specular_intensity = 0.0F;
    };

    [[nodiscard]] inline RenderEnvironment defaultRenderEnvironment() noexcept {
        return {};
    }

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_CORE_RENDER_ENVIRONMENT_HPP
