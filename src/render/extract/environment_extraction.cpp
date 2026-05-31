#include "render/extract/environment_extraction.hpp"

#include "scene/entity.hpp"
#include "scene/world.hpp"

#include "feature/skybox/component.hpp"

namespace delta::grfx::render {

    RenderEnvironment extractRenderEnvironment(scene::World const &world) {
        for (scene::EntityId const entity: world.entities()) {
            if (!world.hasComponent<scene::SkyboxComponent>(entity)) {
                continue;
            }

            scene::SkyboxComponent const &skybox =
                world.component<scene::SkyboxComponent>(entity);
            if (!skybox.enabled) {
                continue;
            }

            return RenderEnvironment{
                .sky_color          = skybox.sky_color,
                .ground_color       = skybox.ground_color,
                .diffuse_intensity  = skybox.diffuse_intensity,
                .specular_intensity = skybox.specular_intensity,
            };
        }

        return defaultRenderEnvironment();
    }

} // namespace delta::grfx::render
