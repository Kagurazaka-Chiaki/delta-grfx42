#ifndef DELTA_GRFX_RENDER_EXTRACT_ENVIRONMENT_EXTRACTION_HPP
#define DELTA_GRFX_RENDER_EXTRACT_ENVIRONMENT_EXTRACTION_HPP

#include "render/core/render_environment.hpp"

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::render {

    [[nodiscard]] RenderEnvironment extractRenderEnvironment(scene::World const &world);

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_EXTRACT_ENVIRONMENT_EXTRACTION_HPP
