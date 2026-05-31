#ifndef DELTA_GRFX_EDITOR_IMGUI_WIDGETS_CAMERA_INSPECTOR_HPP
#define DELTA_GRFX_EDITOR_IMGUI_WIDGETS_CAMERA_INSPECTOR_HPP

#include "camera/camera.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <optional>

namespace delta::grfx::editor::imgui {

    struct CameraInspectorResult {
        bool                          camera_changed         = false;
        bool                          camera_edit_committed  = false;
        bool                          reset_camera_requested = false;
        std::optional<camera::Camera> before_camera;
        std::optional<camera::Camera> after_camera;
    };

    class CameraInspector {
      public:
        [[nodiscard]] CameraInspectorResult draw(scene::World &world, scene::EntityId entity);

      private:
        void beginCameraEdit(camera::Camera const &camera);
        void finishCameraEdit(camera::Camera const &camera, CameraInspectorResult &result);

        std::optional<camera::Camera> edit_start_camera_;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_WIDGETS_CAMERA_INSPECTOR_HPP
