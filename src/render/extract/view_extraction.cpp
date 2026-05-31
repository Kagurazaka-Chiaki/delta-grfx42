#include "render/extract/view_extraction.hpp"

#include "camera/projection.hpp"
#include "math/scalar/scalar.hpp"
#include "render/view/view_builder.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <algorithm>

#include "feature/camera/component.hpp"
#include "feature/camera/world_camera.hpp"

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] math::Scalar viewportAspectRatio(ViewportRect viewport) noexcept {
            int const width  = std::max(1, viewport.width);
            int const height = std::max(1, viewport.height);
            return static_cast<math::Scalar>(width) / static_cast<math::Scalar>(height);
        }

    } // namespace

    ViewBuildDesc buildMainRenderViewDesc(scene::World const &world, ViewportRect viewport) noexcept {
        scene::EntityId const            camera_entity    = scene::findMainCameraEntity(world);
        scene::TransformComponent const &transform        = world.component<delta::grfx::scene::TransformComponent>(camera_entity);
        scene::CameraComponent const    &camera_component = world.component<delta::grfx::scene::CameraComponent>(camera_entity);
        camera::Projection               projection       = camera_component.projection;
        camera::setAspectRatio(projection, viewportAspectRatio(viewport));

        return {
            .camera_to_world = transform.rigidLocalToWorld(),
            .projection      = projection,
            .viewport        = viewport,
        };
    }

} // namespace delta::grfx::render
