#ifndef DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_SECTIONS_HPP
#define DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_SECTIONS_HPP

#include "editor/imgui/inspectors/material_inspector.hpp"
#include "editor/imgui/inspectors/property_schema_inspector_result.hpp"
#include "scene/schema.hpp"

#include <span>
#include <string_view>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::editor::imgui {
    class PropertyGrid;
} // namespace delta::grfx::editor::imgui

namespace delta::grfx::scene {
    class ScenePropertyAccessContext;
    struct ComponentSchema;
} // namespace delta::grfx::scene

namespace delta::grfx::editor::imgui {

    struct EditorCustomInspectorSectionContext {
        scene::ComponentSchema const            &component_schema;
        scene::ScenePropertyAccessContext const &access;
        asset::AssetServer const                &asset_server;
        PropertyGrid                            &grid;
        EditorComponentEditResult               &result;
        MaterialInspector                       &material_inspector;
    };

    using EditorCustomInspectorSectionDrawFn = void (*)(EditorCustomInspectorSectionContext &context);

    // EditorCustomInspectorSectionDesc 注册复杂组件的 editor-only section。
    // 它不属于 scene schema，也不影响 command/render 语义。
    struct EditorCustomInspectorSectionDesc {
        std::string_view                   id;
        std::string_view                   component_id;
        EditorCustomInspectorSectionDrawFn draw = nullptr;
    };

    [[nodiscard]] std::span<EditorCustomInspectorSectionDesc const> editorCustomInspectorSections() noexcept;

    // 复杂组件 UI section 聚合器。
    // Section 可以读取 component draft 做只读详情或 transient runtime preview；
    // 若未来需要持久化修改，应通过 PropertyHandle/EditController/Command API，而不是直接写 component。
    // MaterialInspector 归属于 StaticMeshMaterialOverrideSection，是这里的内部 helper。
    class CustomInspectorSections {
      public:
        void draw(
            scene::ComponentSchema const            &component_schema,
            scene::ScenePropertyAccessContext const &access,
            asset::AssetServer const                &asset_server,
            PropertyGrid                            &grid,
            EditorComponentEditResult               &result
        );

      private:
        MaterialInspector material_inspector_;
    };

    // 绘制 schema action 按钮，并把点击结果转换成 SchemaActionRequest。
    // Action 走 command/action path，不混入 property before/after edit payload。
    void drawSchemaActions(
        scene::ComponentSchema const &component_schema,
        PropertyGrid                 &grid,
        EditorComponentEditResult    &result
    );

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_SECTIONS_HPP
