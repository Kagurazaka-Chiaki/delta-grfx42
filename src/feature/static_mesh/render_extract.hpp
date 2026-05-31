#ifndef DELTA_GRFX_FEATURE_STATIC_MESH_RENDER_EXTRACT_HPP
#define DELTA_GRFX_FEATURE_STATIC_MESH_RENDER_EXTRACT_HPP

#include "render/item/static_mesh_item.hpp"

#include <vector>

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::render {
    class RenderExtractionRegistry;

    [[nodiscard]] std::vector<StaticMeshRenderItem> extractStaticMeshRenderItems(scene::World const &world);

} // namespace delta::grfx::render

namespace delta::grfx::feature {

    void registerStaticMeshRenderFeature(render::RenderExtractionRegistry &registry);

} // namespace delta::grfx::feature

#endif // DELTA_GRFX_FEATURE_STATIC_MESH_RENDER_EXTRACT_HPP
