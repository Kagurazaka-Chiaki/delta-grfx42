#ifndef DELTA_GRFX_EDITOR_VIEWPORT_CAMERA_CONTROLLER_HPP
#define DELTA_GRFX_EDITOR_VIEWPORT_CAMERA_CONTROLLER_HPP

#include "camera/rig.hpp"
#include "editor/viewport/viewport_options.hpp"
#include "scene/entity.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::editor::viewport {

    // CameraControllerInput 是 viewport 交互意图的帧级输入，不直接表示持久 scene 状态。
    struct CameraControllerInput {
        bool                  enabled        = false;
        bool                  hovered        = false;
        bool                  orbit_pressed  = false;
        bool                  orbit_down     = false;
        bool                  pan_pressed    = false;
        bool                  pan_down       = false;
        bool                  look_pressed   = false;
        bool                  look_down      = false;
        bool                  move_forward   = false;
        bool                  move_backward  = false;
        bool                  move_left      = false;
        bool                  move_right     = false;
        bool                  move_down      = false;
        bool                  move_up        = false;
        bool                  fast_down      = false;
        float                 wheel_y        = 0.0F;
        float                 delta_x        = 0.0F;
        float                 delta_y        = 0.0F;
        float                 delta_seconds  = 0.0F;
        int                   render_width   = 1;
        int                   render_height  = 1;
        int                   display_height = 1;
        ViewportCameraRigMode rig_mode       = ViewportCameraRigMode::Orbit;
    };

    // CameraController 将单个 editor viewport 的输入解释为相机操作。
    // 它靠近交互域，不承担全局生命周期、权限或命令分发职责。
    class CameraController {
      public:
        explicit CameraController(std::string viewport_name = {});

        [[nodiscard]] std::string_view viewportName() const noexcept;
        [[nodiscard]] bool             cursorCaptureRequested() const noexcept;

        void syncFromCamera(scene::World const &world, std::optional<math::Vec3> focus = std::nullopt);
        void frameSphere(scene::World &world, math::Vec3 center, math::Scalar radius);
        void updateCamera(scene::World &world, CameraControllerInput const &input);

      private:
        void syncRigFromCamera(camera::Camera const &camera, std::optional<math::Vec3> focus = std::nullopt) noexcept;
        void resetDragState() noexcept;
        void updateOrbitCamera(scene::World &world, scene::EntityId camera_entity, CameraControllerInput const &input);
        void updateFreeLookCamera(scene::World &world, scene::EntityId camera_entity, CameraControllerInput const &input);

        std::string               viewport_name_;
        camera::OrbitCameraRig    orbit_rig_;
        camera::FreeLookCameraRig free_look_rig_;
        ViewportCameraRigMode     rig_mode_                    = ViewportCameraRigMode::Orbit;
        bool                      orbit_dragging_              = false;
        bool                      pan_dragging_                = false;
        bool                      free_look_dragging_          = false;
        bool                      ignore_next_free_look_delta_ = false;
        bool                      cursor_capture_requested_    = false;
    };

} // namespace delta::grfx::editor::viewport

#endif // DELTA_GRFX_EDITOR_VIEWPORT_CAMERA_CONTROLLER_HPP
