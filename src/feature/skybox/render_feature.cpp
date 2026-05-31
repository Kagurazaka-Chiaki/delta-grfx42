#include "feature/skybox/render_feature.hpp"

#include "render/core/render_frame_data.hpp"
#include "render/extract/registry.hpp"
#include "render/extract/skybox_extraction.hpp"

#include "feature/skybox/component.hpp"

namespace delta::grfx::feature {
    namespace {

        void extractSkybox(delta::grfx::scene::World const &world, render::RenderFrameData &frame_data) {
            frame_data.skybox = render::extractSkyboxRenderItem(world);
        }

    } // namespace

    void registerSkyboxRenderFeature(render::RenderExtractionRegistry &registry) {
        registry.add("skybox", extractSkybox);
    }

} // namespace delta::grfx::feature
