#ifndef DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_INSPECTOR_HPP
#define DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_INSPECTOR_HPP

#include "editor/imgui/inspectors/property_schema_edit_controller.hpp"
#include "editor/imgui/inspectors/property_schema_inspector_result.hpp"
#include "editor/imgui/inspectors/property_schema_sections.hpp"
#include "scene/component/registry.hpp"
#include "scene/entity.hpp"
#include "scene/schema.hpp"

#include "schema/runtime/registry.hpp"

namespace delta::grfx::scene {
    class ScenePropertyAccessContext;
    class World;
} // namespace delta::grfx::scene

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::editor::imgui {

    // Schema-driven Inspector 主编排器。
    // 它只串联固定 pipeline：遍历 schema、解析 handle、读取 snapshot、分派 drawer、
    // 交给 edit controller、绘制 custom sections。具体控件绘制和持久化写入都不在这里实现。
    class PropertySchemaInspector {
      public:
        [[nodiscard]] EditorComponentEditReport draw(
            schema::SchemaRegistry const        &registry,
            scene::SceneComponentRegistry const &scene_registry,
            scene::World                        &world,
            scene::EntityId                      entity,
            scene::ComponentSchema const        &schema,
            asset::AssetServer const            &asset_server
        );

      private:
        EditorPropertyEditController edit_controller_;
        CustomInspectorSections      custom_sections_;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_INSPECTOR_HPP
