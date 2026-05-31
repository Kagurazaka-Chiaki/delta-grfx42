#include "editor/viewport/viewport_service.hpp"

#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/mesh/static_mesh_bounds.hpp"
#include "asset/mesh/static_mesh_loader.hpp"
#include "editor/viewport/camera_controller.hpp"
#include "editor/viewport/viewport_panel.hpp"
#include "input/input_snapshot.hpp"
#include "math/matrix.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"
#include "render/server/render_server.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace delta::grfx::editor {
    namespace {

        [[nodiscard]] math::Vec3 transformPoint(math::Mat4x4 const &matrix, math::Vec3 point) noexcept {
            return {
                matrix(0, 0) * point.x + matrix(0, 1) * point.y + matrix(0, 2) * point.z + matrix(0, 3),
                matrix(1, 0) * point.x + matrix(1, 1) * point.y + matrix(1, 2) * point.z + matrix(1, 3),
                matrix(2, 0) * point.x + matrix(2, 1) * point.y + matrix(2, 2) * point.z + matrix(2, 3),
            };
        }

        void includeInBounds(asset::mesh::StaticMeshBounds &bounds, math::Vec3 point) noexcept {
            bounds.minimum.x = std::min(bounds.minimum.x, point.x);
            bounds.minimum.y = std::min(bounds.minimum.y, point.y);
            bounds.minimum.z = std::min(bounds.minimum.z, point.z);
            bounds.maximum.x = std::max(bounds.maximum.x, point.x);
            bounds.maximum.y = std::max(bounds.maximum.y, point.y);
            bounds.maximum.z = std::max(bounds.maximum.z, point.z);
        }

        [[nodiscard]] std::optional<asset::mesh::StaticMeshBounds> worldStaticMeshBounds(
            asset::mesh::StaticMeshBounds const &local_bounds,
            scene::TransformComponent const     &transform
        ) {
            if (!local_bounds.isValid()) {
                return std::nullopt;
            }

            math::Vec3 const min = local_bounds.minimum;
            math::Vec3 const max = local_bounds.maximum;
            std::array const corners{
                math::Vec3{min.x, min.y, min.z},
                math::Vec3{max.x, min.y, min.z},
                math::Vec3{min.x, max.y, min.z},
                math::Vec3{max.x, max.y, min.z},
                math::Vec3{min.x, min.y, max.z},
                math::Vec3{max.x, min.y, max.z},
                math::Vec3{min.x, max.y, max.z},
                math::Vec3{max.x, max.y, max.z},
            };

            math::Mat4x4 const            local_to_world = transform.localToWorldMatrix();
            asset::mesh::StaticMeshBounds result{
                .minimum = transformPoint(local_to_world, corners.front()),
                .maximum = transformPoint(local_to_world, corners.front()),
            };

            for (math::Vec3 const corner: corners) {
                includeInBounds(result, transformPoint(local_to_world, corner));
            }

            return result;
        }

        [[nodiscard]] math::Scalar boundsRadius(asset::mesh::StaticMeshBounds const &bounds, math::Vec3 center) noexcept {
            if (!bounds.isValid()) {
                return math::Scalar{0};
            }

            math::Vec3 const min = bounds.minimum;
            math::Vec3 const max = bounds.maximum;
            std::array const corners{
                math::Vec3{min.x, min.y, min.z},
                math::Vec3{max.x, min.y, min.z},
                math::Vec3{min.x, max.y, min.z},
                math::Vec3{max.x, max.y, min.z},
                math::Vec3{min.x, min.y, max.z},
                math::Vec3{max.x, min.y, max.z},
                math::Vec3{min.x, max.y, max.z},
                math::Vec3{max.x, max.y, max.z},
            };

            math::Scalar radius = 0.0F;
            for (math::Vec3 const corner: corners) {
                radius = std::max(radius, math::length(corner - center));
            }
            return radius;
        }

        [[nodiscard]] bool isFinite(math::Vec3 value) noexcept {
            return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
        }

    } // namespace

    void ViewportService::beginFrame() {
        context_.panel_states.clear();
        context_.requests.clear();
        cursor_capture_requested_ = false;
    }

    void ViewportService::submitPanelState(viewport::ViewportPanelState state) {
        auto const existing_panel = std::ranges::find_if(
            context_.panel_states,
            [&state](viewport::ViewportPanelState const &panel_state) {
                return panel_state.viewport_name == state.viewport_name;
            }
        );
        if (existing_panel != context_.panel_states.end()) {
            *existing_panel = std::move(state);
            return;
        }

        context_.panel_states.push_back(std::move(state));
    }

    void ViewportService::update(scene::World &world) {
        update(world, input::InputSnapshot{});
    }

    void ViewportService::update(scene::World &world, input::InputSnapshot const &input, float delta_seconds) {
        context_.requests.clear();
        cursor_capture_requested_ = false;

        for (viewport::ViewportPanelState const &state: context_.panel_states) {
            if (!state.render_target_available || state.render_width <= 0 || state.render_height <= 0) {
                continue;
            }

            viewport::CameraController &controller = controllerFor(state.viewport_name, world);
            controller.updateCamera(world, cameraInputFor(state, input, delta_seconds));
            cursor_capture_requested_ = cursor_capture_requested_ || controller.cursorCaptureRequested();
            render::ViewportRect viewport{
                .x      = 0,
                .y      = 0,
                .width  = state.render_width,
                .height = state.render_height,
            };
            render::RenderViewportRequest request{
                .viewport_name = state.viewport_name,
                .viewport      = viewport,
            };
            context_.requests.push_back(std::move(request));
        }
    }

    void ViewportService::update(scene::World &world, render::RenderServer &render) {
        update(world, input::InputSnapshot{});
        submit(render);
    }

    void ViewportService::update(
        scene::World               &world,
        render::RenderServer       &render,
        input::InputSnapshot const &input,
        float                       delta_seconds
    ) {
        update(world, input, delta_seconds);
        submit(render);
    }

    void ViewportService::submit(render::RenderServer &render) {
        for (render::RenderViewportRequest const &request: context_.requests) {
            render.submitPreparedViewportRequest(render::RenderViewportRequest{request});
        }
    }

    void ViewportService::syncCameraControllers(scene::World const &world) {
        for (viewport::CameraController &controller: context_.camera_controllers) {
            controller.syncFromCamera(world);
        }
    }

    bool ViewportService::frameStaticMesh(
        scene::World             &world,
        asset::AssetServer const &asset_server,
        scene::EntityId           entity
    ) {
        if (!world.hasComponent<delta::grfx::scene::TransformComponent>(entity) || !world.hasComponent<delta::grfx::scene::StaticMeshComponent>(entity)) {
            return false;
        }

        asset::mesh::StaticMeshAssetLoader const           loader{asset_server};
        std::optional<asset::mesh::StaticMeshBounds> const local_bounds =
            asset::mesh::resolveStaticMeshBounds(loader, world.component<delta::grfx::scene::StaticMeshComponent>(entity).mesh);
        if (!local_bounds.has_value()) {
            return false;
        }

        std::optional<asset::mesh::StaticMeshBounds> const world_bounds =
            worldStaticMeshBounds(*local_bounds, world.component<delta::grfx::scene::TransformComponent>(entity));
        if (!world_bounds.has_value() || !world_bounds->isValid()) {
            return false;
        }

        math::Vec3 const   center = (world_bounds->minimum + world_bounds->maximum) * math::Scalar{0.5F};
        math::Scalar const radius = boundsRadius(*world_bounds, center);
        if (!isFinite(center) || !std::isfinite(radius)) {
            return false;
        }

        if (context_.camera_controllers.empty()) {
            viewport::CameraController controller{"Viewport"};
            controller.syncFromCamera(world);
            context_.camera_controllers.push_back(std::move(controller));
        }

        (void) controllerFor("Viewport", world);
        syncCameraControllers(world);
        for (viewport::CameraController &controller: context_.camera_controllers) {
            if (controller.viewportName() != "Viewport") {
                controller.frameSphere(world, center, radius);
            }
        }
        controllerFor("Viewport", world).frameSphere(world, center, radius);
        return true;
    }

    std::span<render::RenderViewportRequest const> ViewportService::requests() const noexcept {
        return context_.requests;
    }

    bool ViewportService::cursorCaptureRequested() const noexcept {
        return cursor_capture_requested_;
    }

    viewport::CameraController &ViewportService::controllerFor(
        std::string_view    viewport_name,
        scene::World const &world
    ) {
        auto const existing_state = std::ranges::find_if(
            context_.camera_controllers,
            [viewport_name](viewport::CameraController const &controller) {
                return controller.viewportName() == viewport_name;
            }
        );
        if (existing_state != context_.camera_controllers.end()) {
            return *existing_state;
        }

        viewport::CameraController controller{std::string{viewport_name}};
        controller.syncFromCamera(world);
        context_.camera_controllers.push_back(std::move(controller));
        return context_.camera_controllers.back();
    }

    viewport::CameraControllerInput ViewportService::cameraInputFor(
        viewport::ViewportPanelState const &state,
        input::InputSnapshot const         &input,
        float                               delta_seconds
    ) noexcept {
        return viewport::CameraControllerInput{
            .enabled        = state.camera_input_enabled,
            .hovered        = state.image_hovered,
            .orbit_pressed  = input.mouse.left.pressed,
            .orbit_down     = input.mouse.left.down,
            .pan_pressed    = input.mouse.middle.pressed,
            .pan_down       = input.mouse.middle.down,
            .look_pressed   = input.mouse.right.pressed,
            .look_down      = input.mouse.right.down,
            .move_forward   = input.keyboard.w.down,
            .move_backward  = input.keyboard.s.down,
            .move_left      = input.keyboard.a.down,
            .move_right     = input.keyboard.d.down,
            .move_down      = input.keyboard.q.down,
            .move_up        = input.keyboard.e.down,
            .fast_down      = input.modifiers.shift,
            .wheel_y        = input.mouse.wheel_y,
            .delta_x        = input.mouse.delta_x,
            .delta_y        = input.mouse.delta_y,
            .delta_seconds  = delta_seconds,
            .render_width   = state.render_width,
            .render_height  = state.render_height,
            .display_height = state.display_height,
            .rig_mode       = state.camera_rig_mode,
        };
    }

} // namespace delta::grfx::editor
