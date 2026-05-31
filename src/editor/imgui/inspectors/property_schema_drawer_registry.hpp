#ifndef DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_DRAWER_REGISTRY_HPP
#define DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_DRAWER_REGISTRY_HPP

#include "editor/imgui/inspectors/property_handle.hpp"
#include "editor/imgui/inspectors/property_schema.hpp"

#include <string>

#include "schema/property.hpp"
#include "schema/value.hpp"

namespace delta::grfx::editor::imgui {

    class PropertyHandle;
    class PropertyGrid;

    // Drawer 的输入快照：由 inspector 读取一次 property 后生成。
    // Snapshot 让 drawer 只面对当前值和状态，不需要知道 registry、world 或 component draft。
    struct PropertyDrawSnapshot {
        PropertyHandle const        &handle;
        schema::PropertyValue const &value;
        PropertyHandleValueState     state = PropertyHandleValueState::Invalid;
    };

    // Drawer 的输出交互事实。
    // Interaction 只描述用户本帧做了什么，不提交 command，也不直接修改 component。
    struct PropertyInteraction {
        bool                  handled                        = false;
        bool                  changed                        = false;
        bool                  activated                      = false;
        bool                  deactivated_after_edit         = false;
        bool                  canceled                       = false;
        bool                  frame_static_mesh_after_commit = false;
        schema::PropertyValue edited_value;
    };

    using EditorPropertyDrawFn = PropertyInteraction (*)(PropertyGrid &grid, PropertyDrawSnapshot const &snapshot);

    // Drawer 选择键。
    // 选择策略同时考虑 value kind、UI hint、edit policy 和 editor metadata，避免主 inspector 写控件分支。
    struct EditorPropertyDrawerKey {
        schema::PropertyValueKind  value_kind         = schema::PropertyValueKind::Text;
        schema::PropertyUiControl  control            = schema::PropertyUiControl::Default;
        schema::PropertyEditPolicy edit_policy        = schema::PropertyEditPolicy::ReadWrite;
        bool                       has_asset_ref      = false;
        EditorFloatDisplayMode     float_display_mode = EditorFloatDisplayMode::Raw;
    };

    // 静态 drawer strategy 描述。
    // 当前使用函数指针表，不引入虚类、堆注册表或插件式动态注册。
    struct EditorPropertyDrawerDesc {
        EditorPropertyDrawerKey key;
        EditorPropertyDrawFn    draw = nullptr;
    };

    [[nodiscard]] std::string                     imguiId(schema::PropertySchema const &property);
    [[nodiscard]] EditorPropertyDrawerKey         editorPropertyDrawerKeyFor(PropertyHandle const &handle) noexcept;
    [[nodiscard]] EditorPropertyDrawerDesc const *editorPropertyDrawerFor(EditorPropertyDrawerKey const &key) noexcept;

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_DRAWER_REGISTRY_HPP
