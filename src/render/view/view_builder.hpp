#ifndef DELTA_GRFX_RENDER_VIEW_BUILDER_HPP
#define DELTA_GRFX_RENDER_VIEW_BUILDER_HPP

#include "camera/projection.hpp"
#include "math/lie.hpp"
#include "math/matrix.hpp"
#include "render/view/render_view.hpp"

namespace delta::grfx::render {

    struct ViewportRect {
        int x      = 0;
        int y      = 0;
        int width  = 1;
        int height = 1;
    };

    struct ViewBuildDesc {
        math::SE3          camera_to_world = math::SE3::identity();
        camera::Projection projection;
        ViewportRect       viewport;
    };

    template<class NdcT>
    [[nodiscard]] math::Mat4x4 projectionMatrix(camera::Projection const &projection) noexcept;

    class ViewBuilder {
      public:
        [[nodiscard]] RenderView build(ViewBuildDesc const &desc) const noexcept;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_VIEW_BUILDER_HPP
