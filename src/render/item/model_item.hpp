#ifndef DELTA_GRFX_RENDER_ITEM_MODEL_ITEM_HPP
#define DELTA_GRFX_RENDER_ITEM_MODEL_ITEM_HPP

#include "asset/model/model_address.hpp"
#include "asset/model/model_asset.hpp"
#include "core/types.hpp"
#include "math/matrix.hpp"
#include "scene/entity.hpp"

namespace delta::grfx::render {

    // ModelRenderItem 是从 ModelComponent 抽取出的临时渲染意图，并保留 source provenance 地址。
    struct ModelRenderItem {
        scene::EntityId             entity;
        math::Mat4x4                local_to_world = math::Mat4x4::identity();
        asset::model::ModelAssetRef model;
        core::u32                   scene = 0;
        asset::model::ModelAddress  node;
        asset::model::ModelAddress  primitive;
        asset::model::ModelAddress  material;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_ITEM_MODEL_ITEM_HPP
