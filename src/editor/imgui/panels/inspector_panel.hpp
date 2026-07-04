#ifndef DELTA_GRFX_EDITOR_IMGUI_PANELS_INSPECTOR_PANEL_HPP
#define DELTA_GRFX_EDITOR_IMGUI_PANELS_INSPECTOR_PANEL_HPP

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

    struct InspectorSceneCommitReport {
        std::optional<SchemaPropertyEditPayload> schema_property_edit;
        std::optional<SchemaActionRequest>       schema_action_request;
    };

    struct InspectorRenderSessionReport {
        MaterialOverrideAction material_override_action = MaterialOverrideAction::None;
        std::string            material_override_uri;
        render::MaterialDesc   material_override_desc;
    };

    struct InspectorViewportIntentReport {
        bool camera_changed                 = false;
        bool transform_changed              = false;
        bool frame_static_mesh_after_commit = false;
    };

    // InspectorPanelReport 把 UI 检视中的 intent 按下游边界分组。
    // scene_commit 最终进入 command/history；render_session 只影响 editor/runtime 预览；
    // viewport_intent 只请求编辑视图同步或 framing。
    struct InspectorPanelReport {
        schema::SchemaRegistry const *schema_registry = nullptr;
        InspectorSceneCommitReport    scene_commit;
        InspectorRenderSessionReport  render_session;
        InspectorViewportIntentReport viewport_intent;
    };

    // InspectorPanel 是当前 editor 的观察和编辑入口。
    // 它应逐步从 widget 直连 World 迁移到基于 Query/Schema/Command 的组件检视。
    class InspectorPanel {
      public:
        InspectorPanel();

        [[nodiscard]] InspectorPanelReport draw(
            EditorSelection const    &selection,
            scene::World             &world,
            asset::AssetServer const &asset_server
        );

      private:
        schema::SchemaRegistry  schema_registry_;
        PropertySchemaInspector property_schema_inspector_;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_PANELS_INSPECTOR_PANEL_HPP
