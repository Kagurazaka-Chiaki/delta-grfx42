#include "render/view/render_view.hpp"

namespace delta::grfx::render {

    RenderView::RenderView(RenderViewDesc const &desc) noexcept
        : view_{desc.view}
        , projection_{desc.projection}
        , view_projection_{projection_ * view_}
        , camera_position_{desc.camera_position} {
    }

    math::Mat4x4 const &RenderView::view() const noexcept {
        return view_;
    }

    math::Mat4x4 const &RenderView::projection() const noexcept {
        return projection_;
    }

    math::Mat4x4 const &RenderView::viewProjection() const noexcept {
        return view_projection_;
    }

    math::Vec3 const &RenderView::cameraPosition() const noexcept {
        return camera_position_;
    }

} // namespace delta::grfx::render
