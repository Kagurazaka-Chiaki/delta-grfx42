#ifndef DELTA_GRFX_RENDER_EXTRACT_SKYBOX_EXTRACTION_HPP
#define DELTA_GRFX_RENDER_EXTRACT_SKYBOX_EXTRACTION_HPP

#include "render/item/skybox_item.hpp"

#include <optional>

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::render {

    [[nodiscard]] std::optional<SkyboxRenderItem> extractSkyboxRenderItem(scene::World const &world);

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_EXTRACT_SKYBOX_EXTRACTION_HPP
