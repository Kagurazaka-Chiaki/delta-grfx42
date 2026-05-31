#ifndef DELTA_GRFX_RENDER_RENDER_FRAME_DATA_HPP
#define DELTA_GRFX_RENDER_RENDER_FRAME_DATA_HPP

#include "core/types.hpp"
#include "math/vector.hpp"
#include "render/core/render_environment.hpp"
#include "render/item/light_item.hpp"
#include "render/item/model_item.hpp"
#include "render/item/skybox_item.hpp"
#include "render/item/static_mesh_item.hpp"

#include <optional>
#include <vector>

namespace delta::grfx::render {

    struct PointLightItem {
        math::Vec3 position  = {};
        math::Vec3 color     = {1.0F, 1.0F, 1.0F};
        core::f32  intensity = 1.0F;
        core::f32  range     = 10.0F;
    };

    // RenderFrameData 保存从 scene 抽取出的每帧渲染输入，不拥有 GPU 资源。
    struct RenderFrameData {
        std::vector<StaticMeshRenderItem> static_meshes;
        std::vector<ModelRenderItem>      models;
        std::vector<DirectionalLightItem> directional_lights;
        std::vector<PointLightItem>       point_lights;
        std::optional<SkyboxRenderItem>   skybox;
        RenderEnvironment                 environment;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_RENDER_FRAME_DATA_HPP
