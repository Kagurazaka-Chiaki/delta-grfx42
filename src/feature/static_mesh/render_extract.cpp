#include "feature/static_mesh/render_extract.hpp"

#include "render/core/render_frame_data.hpp"
#include "render/extract/registry.hpp"
#include "render/item/static_mesh_item.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <vector>

#include "feature/static_mesh/component.hpp"

namespace delta::grfx::render {

    std::vector<StaticMeshRenderItem> extractStaticMeshRenderItems(scene::World const &world) {
        std::vector<StaticMeshRenderItem> items;
        for (scene::EntityId const entity: world.entities()) {
            if (!world.hasComponent<scene::TransformComponent>(entity) ||
                !world.hasComponent<scene::StaticMeshComponent>(entity)) {
                continue;
            }

            scene::StaticMeshComponent const &static_mesh =
                world.component<scene::StaticMeshComponent>(entity);
            if (!static_mesh.enabled) {
                continue;
            }

            items.push_back({
                .local_to_world     = world.component<scene::TransformComponent>(entity).localToWorldMatrix(),
                .geometry_source    = StaticMeshGeometrySourceKind::StaticMeshAsset,
                .mesh               = static_mesh.mesh,
                .mesh_product       = {},
                .material           = static_mesh.material,
                .material_overrides = static_mesh.material_overrides,
            });
        }
        return items;
    }

} // namespace delta::grfx::render

namespace delta::grfx::feature {
    namespace {

        void extractStaticMeshes(scene::World const &world, render::RenderFrameData &frame_data) {
            frame_data.static_meshes = render::extractStaticMeshRenderItems(world);
        }

    } // namespace

    void registerStaticMeshRenderFeature(render::RenderExtractionRegistry &registry) {
        registry.add("static_mesh", extractStaticMeshes);
    }

} // namespace delta::grfx::feature
