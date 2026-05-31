#include "feature/model/render_extract.hpp"

#include "render/core/render_frame_data.hpp"
#include "render/extract/registry.hpp"
#include "render/item/model_item.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <utility>
#include <vector>

#include "feature/model/component.hpp"

namespace delta::grfx::render {

    std::vector<ModelRenderItem> extractModelRenderItems(scene::World const &world) {
        std::vector<ModelRenderItem> items;
        for (scene::EntityId const entity: world.entities()) {
            if (!world.hasComponent<scene::TransformComponent>(entity) ||
                !world.hasComponent<scene::ModelComponent>(entity)) {
                continue;
            }

            scene::ModelComponent const &model = world.component<scene::ModelComponent>(entity);
            if (!model.enabled) {
                continue;
            }

            ModelRenderItem item{};
            item.entity         = entity;
            item.local_to_world = world.component<scene::TransformComponent>(entity).localToWorldMatrix();
            item.model          = model.model;
            item.scene          = model.scene;
            items.push_back(std::move(item));
        }
        return items;
    }

} // namespace delta::grfx::render

namespace delta::grfx::feature {
    namespace {

        void extractModels(scene::World const &world, render::RenderFrameData &frame_data) {
            frame_data.models = render::extractModelRenderItems(world);
        }

    } // namespace

    void registerModelRenderFeature(render::RenderExtractionRegistry &registry) {
        registry.add("model", extractModels);
    }

} // namespace delta::grfx::feature
