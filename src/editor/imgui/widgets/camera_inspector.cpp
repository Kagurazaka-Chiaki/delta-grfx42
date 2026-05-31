#include "editor/imgui/widgets/camera_inspector.hpp"

#include "camera/camera.hpp"
#include "editor/imgui/widgets/property_grid.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <string>

#include "feature/camera/world_camera.hpp"

namespace delta::grfx::editor::imgui {

    void CameraInspector::beginCameraEdit(camera::Camera const &camera) {
        if (!edit_start_camera_.has_value()) {
            edit_start_camera_ = camera;
        }
    }

    void CameraInspector::finishCameraEdit(camera::Camera const &camera, CameraInspectorResult &result) {
        result.camera_edit_committed = true;
        result.before_camera         = edit_start_camera_.value_or(camera);
        result.after_camera          = camera;
        edit_start_camera_.reset();
    }

    CameraInspectorResult CameraInspector::draw(scene::World &world, scene::EntityId entity) {
        camera::Camera camera = scene::camera(world, entity);

        CameraInspectorResult result{};
        math::Vec3            position = camera.position();
        float                 position_values[3]{
            position.x,
            position.y,
            position.z,
        };
        PropertyGrid grid{"CameraPropertyGrid"};
        if (!grid.begin()) {
            return result;
        }

        bool const position_changed = grid.dragFloat3("Position", "##Position", position_values, 0.05F);
        if (ImGui::IsItemActivated()) {
            beginCameraEdit(camera);
        }
        if (position_changed) {
            camera.setPosition(math::Vec3{position_values[0], position_values[1], position_values[2]});
            scene::setCamera(world, entity, camera);
            result.camera_changed = true;
        }
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            finishCameraEdit(camera, result);
        }

        if (camera.perspectiveProjection() != nullptr) {
            float      vertical_fov_degrees = math::degrees(camera.verticalFovY());
            bool const fov_changed =
                grid.sliderFloat("FOV", "##VerticalFOV", &vertical_fov_degrees, 15.0F, 120.0F, "%.1f deg");
            if (ImGui::IsItemActivated()) {
                beginCameraEdit(camera);
            }
            if (fov_changed) {
                camera.setVerticalFovY(math::radians(vertical_fov_degrees));
                scene::setCamera(world, entity, camera);
                result.camera_changed = true;
            }
            if (ImGui::IsItemDeactivatedAfterEdit()) {
                finishCameraEdit(camera, result);
            }
        }

        float      near_plane   = camera.nearPlane();
        bool const near_changed = grid.dragFloat("Near", "##NearPlane", &near_plane, 0.01F, 0.01F, 10.0F, "%.3f");
        if (ImGui::IsItemActivated()) {
            beginCameraEdit(camera);
        }
        if (near_changed) {
            near_plane = math::minimum(near_plane, camera.farPlane() - 0.001F);
            camera.setNearPlane(math::maximum(near_plane, 0.001F));
            scene::setCamera(world, entity, camera);
            result.camera_changed = true;
        }
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            finishCameraEdit(camera, result);
        }

        float      far_plane = camera.farPlane();
        bool const far_changed =
            grid.dragFloat("Far", "##FarPlane", &far_plane, 1.0F, camera.nearPlane() + 0.001F, 10000.0F, "%.1f");
        if (ImGui::IsItemActivated()) {
            beginCameraEdit(camera);
        }
        if (far_changed) {
            camera.setFarPlane(math::maximum(far_plane, camera.nearPlane() + 0.001F));
            scene::setCamera(world, entity, camera);
            result.camera_changed = true;
        }
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            finishCameraEdit(camera, result);
        }

        grid.textValue("Aspect", std::to_string(camera.aspectRatio()));
        if (grid.button("Action", "Reset Camera##ResetCamera")) {
            result.reset_camera_requested = true;
            result.camera_changed         = false;
        }

        grid.end();
        return result;
    }

} // namespace delta::grfx::editor::imgui
