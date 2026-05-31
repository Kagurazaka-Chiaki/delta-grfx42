#include "editor/viewport/camera_controller.hpp"

#include "camera/camera.hpp"
#include "camera/framing.hpp"
#include "math/scalar.hpp"
#include "math/vector.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "feature/camera/world_camera.hpp"

namespace delta::grfx::editor::viewport {

    CameraController::CameraController(std::string viewport_name)
        : viewport_name_(std::move(viewport_name)) {
    }

    std::string_view CameraController::viewportName() const noexcept {
        return viewport_name_;
    }

    bool CameraController::cursorCaptureRequested() const noexcept {
        return cursor_capture_requested_;
    }

    void CameraController::syncFromCamera(scene::World const &world) {
        syncRigFromCamera(scene::camera(world, scene::findMainCameraEntity(world)));
        resetDragState();
    }

    void CameraController::frameSphere(scene::World &world, math::Vec3 center, math::Scalar radius) {
        scene::EntityId const camera_entity = scene::findMainCameraEntity(world);
        camera::Camera        camera        = scene::camera(world, camera_entity);

        orbit_rig_.setTarget(center);

        math::Scalar const                finite_radius = std::isfinite(radius) ? radius : math::Scalar{0.05F};
        math::Scalar const                safe_radius   = math::maximum(finite_radius, math::Scalar{0.05F});
        std::optional<math::Scalar> const distance      = camera::cameraFrameDistance(camera.verticalFovY(), safe_radius);
        orbit_rig_.setDistance(distance.value_or(safe_radius));
        orbit_rig_.applyTo(camera, scene::World::worldUp());
        scene::setCamera(world, camera_entity, camera);

        resetDragState();
    }

    void CameraController::updateCamera(scene::World &world, CameraControllerInput const &input) {
        cursor_capture_requested_ = false;
        if (!input.enabled) {
            resetDragState();
            return;
        }

        scene::EntityId const camera_entity = scene::findMainCameraEntity(world);
        camera::Camera        camera        = scene::camera(world, camera_entity);
        int const             render_width  = std::max(1, input.render_width);
        int const             render_height = std::max(1, input.render_height);
        camera.setAspectRatio(static_cast<float>(render_width) / static_cast<float>(render_height));
        scene::setCamera(world, camera_entity, camera);

        if (rig_mode_ != input.rig_mode) {
            rig_mode_ = input.rig_mode;
            syncRigFromCamera(camera);
            resetDragState();
        }

        switch (rig_mode_) {
            case ViewportCameraRigMode::Orbit:
                updateOrbitCamera(world, camera_entity, input);
                break;
            case ViewportCameraRigMode::FreeLook:
                updateFreeLookCamera(world, camera_entity, input);
                break;
        }
    }

    void CameraController::syncRigFromCamera(camera::Camera const &camera) noexcept {
        orbit_rig_.syncFromCamera(camera);
        free_look_rig_.syncFromCamera(camera);
    }

    void CameraController::resetDragState() noexcept {
        orbit_dragging_              = false;
        pan_dragging_                = false;
        free_look_dragging_          = false;
        ignore_next_free_look_delta_ = false;
        cursor_capture_requested_    = false;
    }

    void CameraController::updateOrbitCamera(
        scene::World                &world,
        scene::EntityId              camera_entity,
        CameraControllerInput const &input
    ) {
        if (input.hovered && input.orbit_pressed) {
            orbit_dragging_ = true;
        }
        if (input.hovered && input.pan_pressed) {
            pan_dragging_ = true;
        }

        if (!input.orbit_down) {
            orbit_dragging_ = false;
        }
        if (!input.pan_down) {
            pan_dragging_ = false;
        }

        camera::Camera camera = scene::camera(world, camera_entity);
        if (input.hovered && !math::isNearlyZero(input.wheel_y)) {
            orbit_rig_.zoom(input.wheel_y);
            camera = scene::camera(world, camera_entity);
            orbit_rig_.applyTo(camera, scene::World::worldUp());
            scene::setCamera(world, camera_entity, camera);
        }

        if (orbit_dragging_) {
            orbit_rig_.orbit(input.delta_x, input.delta_y);
            camera = scene::camera(world, camera_entity);
            orbit_rig_.applyTo(camera, scene::World::worldUp());
            scene::setCamera(world, camera_entity, camera);
        }

        if (pan_dragging_) {
            camera = scene::camera(world, camera_entity);
            orbit_rig_.pan(input.delta_x, input.delta_y, input.display_height, camera);
            scene::setCamera(world, camera_entity, camera);
        }
    }

    void CameraController::updateFreeLookCamera(
        scene::World                &world,
        scene::EntityId              camera_entity,
        CameraControllerInput const &input
    ) {
        if (input.hovered && input.look_pressed) {
            free_look_dragging_          = true;
            ignore_next_free_look_delta_ = true;
        }
        if (!input.look_down) {
            free_look_dragging_          = false;
            ignore_next_free_look_delta_ = false;
        }

        cursor_capture_requested_ = free_look_dragging_;

        if (input.hovered && input.pan_pressed) {
            pan_dragging_ = true;
        }
        if (!input.pan_down) {
            pan_dragging_ = false;
        }

        camera::Camera camera = scene::camera(world, camera_entity);
        if (input.hovered && !math::isNearlyZero(input.wheel_y)) {
            free_look_rig_.dolly(input.wheel_y, camera);
            scene::setCamera(world, camera_entity, camera);
        }

        if (pan_dragging_) {
            camera = scene::camera(world, camera_entity);
            free_look_rig_.pan(input.delta_x, input.delta_y, camera);
            scene::setCamera(world, camera_entity, camera);
        }

        if (!free_look_dragging_) {
            return;
        }

        camera = scene::camera(world, camera_entity);
        if (ignore_next_free_look_delta_) {
            ignore_next_free_look_delta_ = false;
        } else {
            free_look_rig_.look(input.delta_x, input.delta_y);
        }
        free_look_rig_.applyTo(camera, scene::World::worldUp());
        free_look_rig_.move(
            camera,
            camera::FreeLookMoveInput{
                .forward  = input.move_forward,
                .backward = input.move_backward,
                .left     = input.move_left,
                .right    = input.move_right,
                .down     = input.move_down,
                .up       = input.move_up,
                .fast     = input.fast_down,
            },
            input.delta_seconds,
            scene::World::worldUp()
        );
        scene::setCamera(world, camera_entity, camera);
    }

} // namespace delta::grfx::editor::viewport
