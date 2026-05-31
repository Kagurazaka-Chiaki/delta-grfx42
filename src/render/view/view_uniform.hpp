#ifndef DELTA_GRFX_RENDER_VIEW_UNIFORM_HPP
#define DELTA_GRFX_RENDER_VIEW_UNIFORM_HPP

#include "render/view/render_view.hpp"

namespace delta::grfx::render {

    struct alignas(16) ViewUniform {
        math::Mat4x4 view;
        math::Mat4x4 projection;
        math::Mat4x4 view_projection;
        math::Vec4   camera_position;
    };

    [[nodiscard]] inline ViewUniform viewUniformFrom(RenderView const &view) noexcept {
        math::Vec3 const &camera_position = view.cameraPosition();
        return {
            .view            = view.view(),
            .projection      = view.projection(),
            .view_projection = view.viewProjection(),
            .camera_position = {camera_position.x, camera_position.y, camera_position.z, 1.0F},
        };
    }

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_VIEW_UNIFORM_HPP
