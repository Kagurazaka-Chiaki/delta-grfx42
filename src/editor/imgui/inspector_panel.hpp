#ifndef DELTA_GRFX_EDITOR_IMGUI_INSPECTOR_PANEL_HPP
#define DELTA_GRFX_EDITOR_IMGUI_INSPECTOR_PANEL_HPP

#include "camera/camera.hpp"
#include "editor/editor_selection.hpp"
#include "editor/imgui/inspectors/property_schema_inspector.hpp"
#include "render/resource/material.hpp"
#include "scene/world.hpp"

#include <optional>
#include <string>

#include "schema/runtime/registry.hpp"

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::editor::imgui {

    // InspectorPanelResult 把 UI 检视中的 mutation 意图带回 command 层处理。
    struct InspectorPanelResult {
        bool                                    camera_changed        = false;
        bool                                    camera_edit_committed = false;
        bool                                    transform_changed     = false;
        std::optional<SchemaPropertyEditResult> schema_property_edit;
        std::optional<SchemaActionRequest>      schema_action_request;
        schema::SchemaRegistry const           *schema_registry                = nullptr;
        bool                                    frame_static_mesh_after_commit = false;
        MaterialOverrideAction                  material_override_action       = MaterialOverrideAction::None;
        std::string                             material_override_uri;
        render::MaterialDesc                    material_override_desc;
        std::optional<camera::Camera>           before_camera;
        std::optional<camera::Camera>           after_camera;
    };

    // InspectorPanel 是当前 editor 的观察和编辑入口。
    // 它应逐步从 widget 直连 World 迁移到基于 Query/Schema/Command 的组件检视。
    class InspectorPanel {
      public:
        InspectorPanel();

        [[nodiscard]] InspectorPanelResult draw(
            EditorSelection const    &selection,
            scene::World             &world,
            asset::AssetServer const &asset_server
        );

      private:
        schema::SchemaRegistry  schema_registry_;
        PropertySchemaInspector property_schema_inspector_;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_INSPECTOR_PANEL_HPP
