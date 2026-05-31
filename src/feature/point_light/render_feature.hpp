#ifndef DELTA_GRFX_FEATURE_POINT_LIGHT_RENDER_FEATURE_HPP
#define DELTA_GRFX_FEATURE_POINT_LIGHT_RENDER_FEATURE_HPP

namespace delta::grfx::render {
    class RenderExtractionRegistry;
}

namespace delta::grfx::feature {

    void registerPointLightRenderFeature(render::RenderExtractionRegistry &registry);

} // namespace delta::grfx::feature

#endif // DELTA_GRFX_FEATURE_POINT_LIGHT_RENDER_FEATURE_HPP
