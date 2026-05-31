#ifndef DELTA_GRFX_FEATURE_DIRECTIONAL_LIGHT_RENDER_EXTRACT_HPP
#define DELTA_GRFX_FEATURE_DIRECTIONAL_LIGHT_RENDER_EXTRACT_HPP

#include "render/core/render_frame_data.hpp"
#include "render/extract/registry.hpp"
#include "render/item/light_item.hpp"

#include <vector>

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::render {

    [[nodiscard]] std::vector<DirectionalLightItem> extractDirectionalLights(scene::World const &world);

} // namespace delta::grfx::render

namespace delta::grfx::feature {

    void registerDirectionalLightRenderFeature(render::RenderExtractionRegistry &registry);

} // namespace delta::grfx::feature

#endif // DELTA_GRFX_FEATURE_DIRECTIONAL_LIGHT_RENDER_EXTRACT_HPP
