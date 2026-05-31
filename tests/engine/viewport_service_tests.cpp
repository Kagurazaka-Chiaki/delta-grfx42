#include "asset/asset_server.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "camera/camera.hpp"
#include "editor/viewport/camera_controller.hpp"
#include "editor/viewport/viewport_panel.hpp"
#include "editor/viewport/viewport_service.hpp"
#include "input/input_snapshot.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"
#include "render/server/render_server.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <span>
#include <string>
#include <utility>

#include "feature/camera/world_camera.hpp"
#include "feature/static_mesh/component.hpp"

namespace delta::grfx::editor {
    namespace {

        [[nodiscard]] viewport::ViewportPanelState validPanelState(std::string viewport_name) {
            viewport::ViewportPanelState state{};
            state.viewport_name           = std::move(viewport_name);
            state.render_width            = 640;
            state.render_height           = 360;
            state.display_width           = 640;
            state.display_height          = 360;
            state.image_hovered           = true;
            state.render_target_available = true;
            state.camera_input_enabled    = false;
            return state;
        }

        [[nodiscard]] input::InputSnapshot orbitInput(float delta_x = 0.0F, float delta_y = 0.0F) {
            input::InputSnapshot input{};
            input.mouse.left.down = true;
            input.mouse.delta_x   = delta_x;
            input.mouse.delta_y   = delta_y;
            return input;
        }

        [[nodiscard]] input::InputSnapshot freeLookInput(float delta_x = 0.0F, float delta_y = 0.0F) {
            input::InputSnapshot input{};
            input.mouse.right.down = true;
            input.mouse.delta_x    = delta_x;
            input.mouse.delta_y    = delta_y;
            return input;
        }

        [[nodiscard]] math::Vec3 cameraForward(camera::Camera const &camera) {
            return camera.cameraToWorld().transformVector(math::Vec3{0.0F, 0.0F, -1.0F});
        }

        TEST_CASE("viewport service creates render viewport request from valid panel state") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            ViewportService service;
            service.beginFrame();

            service.submitPanelState(validPanelState("Viewport"));
            service.update(world);

            std::span<render::RenderViewportRequest const> const requests = service.requests();
            CHECK(requests.size() == 1U);
            if (requests.empty()) {
                return;
            }
            CHECK(requests.front().viewport_name == "Viewport");
            CHECK(requests.front().viewport.x == 0);
            CHECK(requests.front().viewport.y == 0);
            CHECK(requests.front().viewport.width == 640);
            CHECK(requests.front().viewport.height == 360);
        }

        TEST_CASE("viewport service skips unavailable or invalid panel states") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            ViewportService service;
            service.beginFrame();

            viewport::ViewportPanelState unavailable = validPanelState("Viewport");
            unavailable.render_target_available      = false;
            service.submitPanelState(unavailable);

            viewport::ViewportPanelState invalid_size = validPanelState("Preview");
            invalid_size.render_width                 = 0;
            service.submitPanelState(invalid_size);

            service.update(world);

            CHECK(service.requests().empty());
        }

        TEST_CASE("viewport service replaces duplicate panel state by viewport name") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            ViewportService service;
            service.beginFrame();

            service.submitPanelState(validPanelState("Viewport"));
            viewport::ViewportPanelState replacement = validPanelState("Viewport");
            replacement.render_width                 = 320;
            replacement.render_height                = 200;
            service.submitPanelState(replacement);

            service.update(world);

            std::span<render::RenderViewportRequest const> const requests = service.requests();
            CHECK(requests.size() == 1U);
            if (requests.empty()) {
                return;
            }
            CHECK(requests.front().viewport_name == "Viewport");
            CHECK(requests.front().viewport.width == 320);
            CHECK(requests.front().viewport.height == 200);
        }

        TEST_CASE("viewport service starts orbit from hovered left press and stops on release") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            scene::EntityId const camera_entity    = scene::findMainCameraEntity(world);
            math::Vec3 const      initial_position = scene::camera(world, camera_entity).position();
            ViewportService       service;

            viewport::ViewportPanelState state = validPanelState("Viewport");
            state.camera_input_enabled         = true;

            input::InputSnapshot press = orbitInput();
            press.mouse.left.pressed   = true;
            service.beginFrame();
            service.submitPanelState(state);
            service.update(world, press);

            input::InputSnapshot drag = orbitInput(12.0F, -4.0F);
            service.beginFrame();
            service.submitPanelState(state);
            service.update(world, drag);

            math::Vec3 const dragged_position = scene::camera(world, camera_entity).position();
            CHECK(dragged_position != initial_position);

            input::InputSnapshot release{};
            release.mouse.delta_x = 20.0F;
            service.beginFrame();
            service.submitPanelState(state);
            service.update(world, release);

            CHECK(scene::camera(world, camera_entity).position() == dragged_position);
        }

        TEST_CASE("viewport service ignores camera input when disabled or not hovered") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            scene::EntityId const camera_entity    = scene::findMainCameraEntity(world);
            math::Vec3 const      initial_position = scene::camera(world, camera_entity).position();
            ViewportService       service;

            viewport::ViewportPanelState disabled = validPanelState("Viewport");
            disabled.camera_input_enabled         = false;
            input::InputSnapshot wheel{};
            wheel.mouse.wheel_y = 1.0F;
            service.beginFrame();
            service.submitPanelState(disabled);
            service.update(world, wheel);
            CHECK(scene::camera(world, camera_entity).position() == initial_position);

            viewport::ViewportPanelState not_hovered = validPanelState("Viewport");
            not_hovered.camera_input_enabled         = true;
            not_hovered.image_hovered                = false;
            service.beginFrame();
            service.submitPanelState(not_hovered);
            service.update(world, wheel);
            CHECK(scene::camera(world, camera_entity).position() == initial_position);
        }

        TEST_CASE("viewport service pans while middle mouse is held") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            scene::EntityId const camera_entity    = scene::findMainCameraEntity(world);
            math::Vec3 const      initial_position = scene::camera(world, camera_entity).position();
            ViewportService       service;

            viewport::ViewportPanelState state = validPanelState("Viewport");
            state.camera_input_enabled         = true;

            input::InputSnapshot press{};
            press.mouse.middle.down    = true;
            press.mouse.middle.pressed = true;
            service.beginFrame();
            service.submitPanelState(state);
            service.update(world, press);

            input::InputSnapshot drag{};
            drag.mouse.middle.down = true;
            drag.mouse.delta_x     = 10.0F;
            drag.mouse.delta_y     = 5.0F;
            service.beginFrame();
            service.submitPanelState(state);
            service.update(world, drag);

            CHECK(scene::camera(world, camera_entity).position() != initial_position);
        }

        TEST_CASE("viewport service free-look rotates while right mouse is held") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            scene::EntityId const camera_entity   = scene::findMainCameraEntity(world);
            math::Vec3 const      initial_forward = cameraForward(scene::camera(world, camera_entity));
            ViewportService       service;

            viewport::ViewportPanelState state = validPanelState("Viewport");
            state.camera_input_enabled         = true;
            state.camera_rig_mode              = viewport::ViewportCameraRigMode::FreeLook;

            input::InputSnapshot press = freeLookInput();
            press.mouse.right.pressed  = true;
            service.beginFrame();
            service.submitPanelState(state);
            service.update(world, press);
            CHECK(service.cursorCaptureRequested());

            input::InputSnapshot drag = freeLookInput(20.0F, -8.0F);
            service.beginFrame();
            service.submitPanelState(state);
            service.update(world, drag);

            CHECK(service.cursorCaptureRequested());
            CHECK(!math::isNearlyEqual(cameraForward(scene::camera(world, camera_entity)), initial_forward));

            input::InputSnapshot release{};
            service.beginFrame();
            service.submitPanelState(state);
            service.update(world, release);
            CHECK_FALSE(service.cursorCaptureRequested());
        }

        TEST_CASE("viewport service free-look moves with keyboard while right mouse is held") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            scene::EntityId const camera_entity    = scene::findMainCameraEntity(world);
            math::Vec3 const      initial_position = scene::camera(world, camera_entity).position();
            ViewportService       service;

            viewport::ViewportPanelState state = validPanelState("Viewport");
            state.camera_input_enabled         = true;
            state.camera_rig_mode              = viewport::ViewportCameraRigMode::FreeLook;

            input::InputSnapshot press = freeLookInput();
            press.mouse.right.pressed  = true;
            service.beginFrame();
            service.submitPanelState(state);
            service.update(world, press, 1.0F);

            input::InputSnapshot move = freeLookInput();
            move.keyboard.w.down      = true;
            service.beginFrame();
            service.submitPanelState(state);
            service.update(world, move, 1.0F);

            CHECK(scene::camera(world, camera_entity).position() != initial_position);
        }

        TEST_CASE("viewport service free-look ignores keyboard movement before look drag starts") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            scene::EntityId const camera_entity    = scene::findMainCameraEntity(world);
            math::Vec3 const      initial_position = scene::camera(world, camera_entity).position();
            ViewportService       service;

            viewport::ViewportPanelState state = validPanelState("Viewport");
            state.camera_input_enabled         = true;
            state.camera_rig_mode              = viewport::ViewportCameraRigMode::FreeLook;

            input::InputSnapshot move_without_look{};
            move_without_look.keyboard.w.down = true;
            service.beginFrame();
            service.submitPanelState(state);
            service.update(world, move_without_look, 1.0F);
            CHECK(scene::camera(world, camera_entity).position() == initial_position);

            viewport::ViewportPanelState not_hovered = state;
            not_hovered.image_hovered                = false;
            input::InputSnapshot press               = freeLookInput();
            press.mouse.right.pressed                = true;
            service.beginFrame();
            service.submitPanelState(not_hovered);
            service.update(world, press, 1.0F);

            input::InputSnapshot move = freeLookInput();
            move.keyboard.w.down      = true;
            service.beginFrame();
            service.submitPanelState(not_hovered);
            service.update(world, move, 1.0F);
            CHECK(scene::camera(world, camera_entity).position() == initial_position);
            CHECK_FALSE(service.cursorCaptureRequested());
        }

        TEST_CASE("viewport service frames static mesh world bounds") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            scene::EntityId const     entity = world.createEntity("FrameTarget");
            scene::TransformComponent transform{};
            transform.translation = math::Vec3{10.0F, 20.0F, 30.0F};
            transform.scale       = math::Vec3{2.0F, 4.0F, 6.0F};
            world.setComponent(entity, transform);
            world.setComponent(
                entity,
                scene::StaticMeshComponent{
                    .enabled = true,
                    .mesh    = asset::mesh::builtinCubeStaticMeshAssetRef(),
                }
            );

            asset::AssetServer const asset_server;
            ViewportService          service;

            CHECK(service.frameStaticMesh(world, asset_server, entity));

            camera::Camera const camera           = scene::camera(world, scene::findMainCameraEntity(world));
            math::Vec3 const     center           = transform.translation;
            math::Vec3 const     expected_forward = math::normalized(center - camera.position());
            math::Scalar const   radius           = math::length(math::Vec3{1.0F, 2.0F, 3.0F});
            math::Scalar const   expected_distance =
                (radius / std::tan(camera.verticalFovY() * 0.5F)) * 1.2F;

            CHECK(math::isNearlyEqual(cameraForward(camera), expected_forward));
            CHECK(math::length(camera.position() - center) >= expected_distance - 0.001F);
        }

        TEST_CASE("viewport service does not move camera for missing static mesh bounds") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            scene::EntityId const entity = world.createEntity("MissingBoundsTarget");
            world.setComponent(entity, scene::TransformComponent{});
            world.setComponent(
                entity,
                scene::StaticMeshComponent{
                    .enabled = true,
                    .mesh    = asset::mesh::assetStaticMeshAssetRef("content://models/missing.obj"),
                }
            );
            camera::Camera const before_camera = scene::camera(world, scene::findMainCameraEntity(world));

            asset::AssetServer const asset_server;
            ViewportService          service;

            CHECK_FALSE(service.frameStaticMesh(world, asset_server, entity));
            CHECK(scene::camera(world, scene::findMainCameraEntity(world)).position() == before_camera.position());
        }

        TEST_CASE("camera controller frames zero radius target without invalid camera values") {
            scene::World world{};
            (void) scene::ensureMainCamera(world);
            viewport::CameraController controller{"Viewport"};
            math::Vec3 const           center{2.0F, 3.0F, 4.0F};
            controller.syncFromCamera(world);

            controller.frameSphere(world, center, 0.0F);

            camera::Camera const camera = scene::camera(world, scene::findMainCameraEntity(world));
            CHECK(std::isfinite(camera.position().x));
            CHECK(std::isfinite(camera.position().y));
            CHECK(std::isfinite(camera.position().z));
            CHECK(math::isNearlyEqual(cameraForward(camera), math::normalized(center - camera.position())));
        }

    } // namespace
} // namespace delta::grfx::editor
