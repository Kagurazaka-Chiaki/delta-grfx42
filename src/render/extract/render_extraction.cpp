#include "render/extract/render_extraction.hpp"

#include "render/extract/environment_extraction.hpp"
#include "render/extract/registry.hpp"
#include "scene/world.hpp"

#include "feature/directional_light/render_extract.hpp"
#include "feature/model/render_extract.hpp"
#include "feature/point_light/render_feature.hpp"
#include "feature/skybox/render_feature.hpp"
#include "feature/static_mesh/render_extract.hpp"

namespace delta::grfx::render {
    namespace {

        void extractEnvironment(scene::World const &world, RenderFrameData &frame_data) {
            frame_data.environment = extractRenderEnvironment(world);
        }

    } // namespace

    void registerBuiltinRenderExtractors(RenderExtractionRegistry &registry) {
        feature::registerDirectionalLightRenderFeature(registry);
        feature::registerPointLightRenderFeature(registry);
        feature::registerSkyboxRenderFeature(registry);
        feature::registerStaticMeshRenderFeature(registry);
        feature::registerModelRenderFeature(registry);
        registry.add("environment", extractEnvironment);
    }

    RenderFrameData extractRenderFrameData(scene::World const &world) {
        RenderFrameData          frame_data;
        RenderExtractionRegistry registry;
        registerBuiltinRenderExtractors(registry);
        registry.extractAll(world, frame_data);
        return frame_data;
    }

} // namespace delta::grfx::render
