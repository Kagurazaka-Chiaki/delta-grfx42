#include "feature/point_light/render_feature.hpp"

#include "render/core/render_frame_data.hpp"
#include "render/extract/registry.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/world.hpp"

#include "feature/point_light/component.hpp"

namespace delta::grfx::feature {
    namespace {

        void extractPointLights(scene::World const &world, render::RenderFrameData &frame_data) {
            for (scene::EntityId const entity: world.entities()) {
                if (!world.hasComponent<scene::TransformComponent>(entity) ||
                    !world.hasComponent<scene::PointLightComponent>(entity)) {
                    continue;
                }

                scene::PointLightComponent const &light = world.component<scene::PointLightComponent>(entity);
                if (!light.enabled) {
                    continue;
                }

                scene::TransformComponent const &transform = world.component<scene::TransformComponent>(entity);
                frame_data.point_lights.push_back(render::PointLightItem{
                    .position  = transform.translation,
                    .color     = light.color,
                    .intensity = light.intensity,
                    .range     = light.range,
                });
            }
        }

    } // namespace

    void registerPointLightRenderFeature(render::RenderExtractionRegistry &registry) {
        registry.add("point_light", extractPointLights);
    }

} // namespace delta::grfx::feature
