#include "render/extract/skybox_extraction.hpp"

#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <optional>

#include "feature/skybox/component.hpp"

namespace delta::grfx::render {

    std::optional<SkyboxRenderItem> extractSkyboxRenderItem(scene::World const &world) {
        for (scene::EntityId const entity: world.entities()) {
            if (!world.hasComponent<scene::SkyboxComponent>(entity)) {
                continue;
            }

            scene::SkyboxComponent const &skybox =
                world.component<scene::SkyboxComponent>(entity);
            if (!skybox.enabled) {
                continue;
            }

            return SkyboxRenderItem{
                .enabled         = skybox.enabled,
                .faces           = skybox.faces,
                .environment_map = skybox.environment_map,
            };
        }

        return std::nullopt;
    }

} // namespace delta::grfx::render
