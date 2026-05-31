#ifndef DELTA_GRFX_RENDER_EXTRACTION_HPP
#define DELTA_GRFX_RENDER_EXTRACTION_HPP

#include "render/core/render_frame_data.hpp"

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::render {

    class RenderExtractionRegistry;

    void registerBuiltinRenderExtractors(RenderExtractionRegistry &registry);

    [[nodiscard]] RenderFrameData extractRenderFrameData(scene::World const &world);

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_EXTRACTION_HPP
