#ifndef DELTA_GRFX_RENDER_RENDER_VIEW_HPP
#define DELTA_GRFX_RENDER_RENDER_VIEW_HPP

#include "math/matrix.hpp"
#include "math/vector.hpp"

namespace delta::grfx::render {

    struct RenderViewDesc {
        math::Mat4x4 view            = math::Mat4x4::identity();
        math::Mat4x4 projection      = math::Mat4x4::identity();
        math::Vec3   camera_position = {};
    };

    class RenderView {
      public:
        explicit RenderView(RenderViewDesc const &desc) noexcept;

        [[nodiscard]] math::Mat4x4 const &view() const noexcept;
        [[nodiscard]] math::Mat4x4 const &projection() const noexcept;
        [[nodiscard]] math::Mat4x4 const &viewProjection() const noexcept;
        [[nodiscard]] math::Vec3 const   &cameraPosition() const noexcept;

      private:
        math::Mat4x4 view_;
        math::Mat4x4 projection_;
        math::Mat4x4 view_projection_;
        math::Vec3   camera_position_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_RENDER_VIEW_HPP
