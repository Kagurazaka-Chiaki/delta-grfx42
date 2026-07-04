#include "render/view/debug_view_override.hpp"

#include "camera/projection.hpp"
#include "math/lie.hpp"
#include "math/matrix.hpp"
#include "math/scalar.hpp"
#include "render/view/view_builder.hpp"

#include <algorithm>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] math::Scalar viewportAspectRatio(ViewportRect viewport) noexcept {
            int const width  = std::max(1, viewport.width);
            int const height = std::max(1, viewport.height);
            return static_cast<math::Scalar>(width) / static_cast<math::Scalar>(height);
        }

        [[nodiscard]] math::Mat4x4 fixedTranslateViewMatrix() noexcept {
            math::Mat4x4 result = math::Mat4x4::identity();
            result(2, 3)        = -4.0F;
            return result;
        }

        [[nodiscard]] math::Mat4x4 orthographicProjectionMatrix(ViewportRect viewport) noexcept {
            ViewBuilder const                    view_builder;
            camera::OrthographicProjection const projection{
                .vertical_size = 4.0F,
                .aspect_ratio  = viewportAspectRatio(viewport),
                .near_plane    = 0.1F,
                .far_plane     = 1000.0F,
            };
            RenderView const ortho_view = view_builder.build(
                ViewBuildDesc{
                    .camera_to_world = math::SE3::identity(),
                    .projection      = projection,
                    .viewport        = viewport,
                }
            );
            return ortho_view.projection();
        }

    } // namespace

    RenderView applyDebugViewOverride(
        RenderView const  &view,
        ViewportRect       viewport,
        RenderDebugOptions debug_options
    ) noexcept {
        math::Mat4x4 view_matrix = view.view();
        if (debug_options.view == ViewDebugMode::FixedTranslate) {
            view_matrix = fixedTranslateViewMatrix();
        }

        math::Mat4x4 projection_matrix = view.projection();
        if (debug_options.projection == ProjectionDebugMode::Identity) {
            projection_matrix = math::Mat4x4::identity();
        } else if (debug_options.projection == ProjectionDebugMode::Orthographic) {
            projection_matrix = orthographicProjectionMatrix(viewport);
        }

        return RenderView{
            {
             .view            = view_matrix,
             .projection      = projection_matrix,
             .camera_position = view.cameraPosition(),
             }
        };
    }

} // namespace delta::grfx::render
