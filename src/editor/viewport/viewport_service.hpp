#ifndef DELTA_GRFX_EDITOR_VIEWPORT_VIEWPORT_SERVICE_HPP
#define DELTA_GRFX_EDITOR_VIEWPORT_VIEWPORT_SERVICE_HPP

#include "editor/viewport/viewport_context.hpp"
#include "input/input_snapshot.hpp"
#include "scene/entity.hpp"

#include <span>
#include <string_view>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::render {
    class RenderServer;
}

namespace delta::grfx::editor {

    // ViewportService 协调 editor viewport 的输入解释、相机控制和渲染请求生成。
    // 它是 editor 侧服务边界，不应成为 scene 状态或 render 后端资源的权威。
    class ViewportService {
      public:
        void beginFrame();
        void submitPanelState(viewport::ViewportPanelState state);
        void update(scene::World &world);
        void update(scene::World &world, input::InputSnapshot const &input, float delta_seconds = 0.0F);
        void update(scene::World &world, render::RenderServer &render);
        void update(
            scene::World               &world,
            render::RenderServer       &render,
            input::InputSnapshot const &input,
            float                       delta_seconds = 0.0F
        );
        void               submit(render::RenderServer &render);
        void               syncCameraControllers(scene::World const &world);
        [[nodiscard]] bool frameStaticMesh(
            scene::World             &world,
            asset::AssetServer const &asset_server,
            scene::EntityId           entity
        );

        [[nodiscard]] std::span<render::RenderViewportRequest const> requests() const noexcept;
        [[nodiscard]] bool                                           cursorCaptureRequested() const noexcept;

      private:
        [[nodiscard]] viewport::CameraController &controllerFor(
            std::string_view    viewport_name,
            scene::World const &world
        );

        [[nodiscard]] static viewport::CameraControllerInput cameraInputFor(
            viewport::ViewportPanelState const &state,
            input::InputSnapshot const         &input,
            float                               delta_seconds
        ) noexcept;

        viewport::ViewportContext context_;
        bool                      cursor_capture_requested_ = false;
    };

} // namespace delta::grfx::editor

#endif // DELTA_GRFX_EDITOR_VIEWPORT_VIEWPORT_SERVICE_HPP
