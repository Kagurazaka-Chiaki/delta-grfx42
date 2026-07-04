#ifndef DELTA_GRFX_RENDER_ITEM_LIGHT_ITEM_HPP
#define DELTA_GRFX_RENDER_ITEM_LIGHT_ITEM_HPP

#include "math/vector.hpp"

namespace delta::grfx::render {

    // DirectionalLightItem 是从 scene 抽取出的每帧临时光源数据，不代表 GPU 资源。
    struct DirectionalLightItem {
        math::Vec3 direction = {0.0F, 0.0F, -1.0F};
        math::Vec3 color     = {1.0F, 1.0F, 1.0F};
        float      intensity = 1.0F;
    };

    // PointLightItem 是从 scene 抽取出的每帧临时点光源数据，不代表 GPU 资源。
    struct PointLightItem {
        math::Vec3 position  = {};
        math::Vec3 color     = {1.0F, 1.0F, 1.0F};
        float      intensity = 1.0F;
        float      range     = 10.0F;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_ITEM_LIGHT_ITEM_HPP
