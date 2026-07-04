#ifndef DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_INTERACTION_CONTROLLER_HPP
#define DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_INTERACTION_CONTROLLER_HPP

#include "command/core/command.hpp"
#include "scene/entity.hpp"

#include <string_view>

namespace delta::grfx {

    namespace asset {
        class AssetServer;
    }

    namespace input {
        struct InputSnapshot;
    }

    namespace render {
        class RenderServer;
    }

    namespace scene {
        class World;
    }

    namespace editor {
        class EditorState;
        class ViewportService;
    } // namespace editor

} // namespace delta::grfx

namespace delta::grfx::editor::imgui {

    struct HierarchyPanelReport;
    struct InspectorPanelReport;

    struct HierarchyInteractionOutcome {
        bool reparent_attempted = false;
        bool reparent_succeeded = false;
    };

    // EditorInteractionController 解释 panel report，并把 intent 路由到 command/render/viewport。
    class EditorInteractionController {
      public:
        EditorInteractionController(EditorState &state, ViewportService &viewport_service);

        void                                      beginFrame(scene::World const &world, render::RenderServer &render);
        void                                      handleKeyboardShortcuts(scene::World &world, input::InputSnapshot const &input);
        void                                      executeCommandAction(std::string_view action_id, scene::World &world);
        void                                      applyCommandChanges(command::CommandChangeFlags flags, scene::World &world);
        [[nodiscard]] HierarchyInteractionOutcome handleHierarchyReport(
            HierarchyPanelReport const &report,
            scene::World               &world
        );
        void handleInspectorReport(
            InspectorPanelReport const &report,
            scene::World               &world,
            asset::AssetServer const   &asset_server,
            render::RenderServer       &render
        );
        void handleDebugPanelChanged(render::RenderServer &render);
        void resetCamera(scene::World &world, scene::EntityId camera_entity);

      private:
        EditorState     &state_;
        ViewportService &viewport_service_;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_HOST_EDITOR_INTERACTION_CONTROLLER_HPP
