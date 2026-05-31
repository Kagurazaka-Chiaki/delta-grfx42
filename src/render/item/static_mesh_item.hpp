#ifndef DELTA_GRFX_RENDER_ITEM_STATIC_MESH_ITEM_HPP
#define DELTA_GRFX_RENDER_ITEM_STATIC_MESH_ITEM_HPP

#include "asset/material/material_asset.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/model/model_product.hpp"
#include "math/matrix.hpp"

#include <vector>

#include "feature/static_mesh/component.hpp"

namespace delta::grfx::render {

    enum class StaticMeshGeometrySourceKind {
        StaticMeshAsset,
        ModelStaticMeshProduct,
    };

    // StaticMeshRenderItem 是每帧从 scene 抽取出的临时提交项；它不是持久 component，也不是 GPU 资源。
    struct StaticMeshRenderItem {
        math::Mat4x4                                   local_to_world  = math::Mat4x4::identity();
        StaticMeshGeometrySourceKind                   geometry_source = StaticMeshGeometrySourceKind::StaticMeshAsset;
        asset::mesh::StaticMeshAssetRef                mesh            = asset::mesh::builtinCubeStaticMeshAssetRef();
        asset::model::StaticMeshProductRef             mesh_product;
        asset::material::MaterialAssetRef              material = asset::material::builtinDefaultMaterialAssetRef();
        std::vector<scene::StaticMeshMaterialOverride> material_overrides;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_ITEM_STATIC_MESH_ITEM_HPP
