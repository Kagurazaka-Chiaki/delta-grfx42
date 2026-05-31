#ifndef DELTA_GRFX_EDITOR_IMGUI_HIERARCHY_PANEL_HPP
#define DELTA_GRFX_EDITOR_IMGUI_HIERARCHY_PANEL_HPP

#include "command/core/command.hpp"
#include "editor/editor_command_host.hpp"
#include "editor/editor_selection.hpp"
#include "scene/world.hpp"

namespace delta::grfx::editor::imgui {

    class HierarchyPanel {
      public:
        [[nodiscard]] command::CommandChangeFlags draw(
            scene::World      &world,
            EditorSelection   &selection,
            EditorCommandHost &command_host
        );

      private:
        bool show_reparent_error_ = false;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_HIERARCHY_PANEL_HPP
