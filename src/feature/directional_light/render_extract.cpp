#include "feature/directional_light/render_extract.hpp"

#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <vector>

#include "feature/directional_light/component.hpp"

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] math::Vec3 directionalLightDirection(scene::TransformComponent const &transform) noexcept {
            return math::normalized(transform.rigidLocalToWorld().transformVector({0.0F, 0.0F, -1.0F}));
        }

    } // namespace

    std::vector<DirectionalLightItem> extractDirectionalLights(scene::World const &world) {
        std::vector<DirectionalLightItem> items;
        for (scene::EntityId const entity: world.entities()) {
            if (!world.hasComponent<delta::grfx::scene::TransformComponent>(entity) ||
                !world.hasComponent<scene::DirectionalLightComponent>(entity)) {
                continue;
            }

            scene::DirectionalLightComponent const &light =
                world.component<scene::DirectionalLightComponent>(entity);
            if (!light.enabled) {
                continue;
            }

            items.push_back({
                .direction = directionalLightDirection(world.component<delta::grfx::scene::TransformComponent>(entity)),
                .color     = light.color,
                .intensity = light.intensity,
            });
        }
        return items;
    }

} // namespace delta::grfx::render

namespace delta::grfx::feature {
    namespace {

        void extractDirectionalLightItems(scene::World const &world, render::RenderFrameData &frame_data) {
            frame_data.directional_lights = render::extractDirectionalLights(world);
        }

    } // namespace

    void registerDirectionalLightRenderFeature(render::RenderExtractionRegistry &registry) {
        registry.add("directional_light", extractDirectionalLightItems);
    }

} // namespace delta::grfx::feature
