#ifndef DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_INSPECTOR_RESULT_HPP
#define DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_INSPECTOR_RESULT_HPP

#include "render/resource/material.hpp"
#include "scene/schema.hpp"

#include <optional>
#include <string>

#include "schema/value.hpp"

namespace delta::grfx::editor::imgui {

    enum class MaterialOverrideAction {
        None,
        Set,
        Clear,
    };

    // 单个 schema property commit 后交给 command 层的 before/after 载荷。
    // Inspector 不直接创建 undo command，只返回足够的属性身份和值快照。
    struct SchemaPropertyEditPayload {
        std::string           component_id;
        std::string           property_id;
        schema::PropertyValue before_value;
        schema::PropertyValue after_value;
    };

    // schema action 的 UI 请求。
    // Action 不是 property；它通过 command_id 路由到 editor command/action path。
    struct SchemaActionRequest {
        std::string component_id;
        std::string action_id;
        std::string command_id;
    };

    // 一个组件 Inspector draw pass 的聚合结果。
    // 这里同时承载 schema property edit、schema action request 和 editor-only transient preview 结果。
    struct EditorComponentEditReport {
        bool                                     changed = false;
        std::optional<SchemaPropertyEditPayload> schema_property_edit;
        std::optional<SchemaActionRequest>       schema_action_request;
        std::string                              component_id;
        scene::SceneComponentKind                component_kind = scene::SceneComponentKind::Identity;
        // Material override 是 editor/render runtime preview 结果，不是 schema property edit。
        MaterialOverrideAction material_override_action = MaterialOverrideAction::None;
        std::string            material_override_uri;
        render::MaterialDesc   material_override_desc;
        bool                   frame_static_mesh_after_commit = false;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_INSPECTOR_RESULT_HPP
