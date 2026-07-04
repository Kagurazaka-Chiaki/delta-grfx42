#ifndef DELTA_GRFX_EDITOR_IMGUI_PANELS_HIERARCHY_PANEL_HPP
#define DELTA_GRFX_EDITOR_IMGUI_PANELS_HIERARCHY_PANEL_HPP

#include "editor/editor_selection.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <optional>

namespace delta::grfx::editor::imgui {

    struct HierarchyReparentIntent {
        scene::EntityId                entity;
        std::optional<scene::EntityId> parent;
    };

    struct HierarchyPanelReport {
        std::optional<HierarchyReparentIntent> reparent;
    };

    class HierarchyPanel {
      public:
        [[nodiscard]] HierarchyPanelReport draw(scene::World &world, EditorSelection &selection);
        void                               setReparentCommandSucceeded(bool succeeded) noexcept;

      private:
        bool show_reparent_error_ = false;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_PANELS_HIERARCHY_PANEL_HPP
