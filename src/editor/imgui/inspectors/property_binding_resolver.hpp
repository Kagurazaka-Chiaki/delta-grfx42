#ifndef DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_BINDING_RESOLVER_HPP
#define DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_BINDING_RESOLVER_HPP

#include "editor/imgui/inspectors/property_handle.hpp"

namespace delta::grfx::schema {
    class SchemaRegistry;
    struct PropertySchema;
} // namespace delta::grfx::schema

namespace delta::grfx::scene {
    class ScenePropertyAccessContext;
    struct ComponentSchema;
} // namespace delta::grfx::scene

namespace delta::grfx::editor::imgui {

    // 将 schema property binding 解析成 editor 可使用的 PropertyHandle。
    // Resolver 只做绑定校验和句柄创建，不修改数据、不保存编辑事务状态，也不重新实现 schema traversal。
    [[nodiscard]] PropertyHandle resolvePropertyHandle(
        schema::SchemaRegistry const      &registry,
        scene::ScenePropertyAccessContext &access,
        scene::ComponentSchema const      &component_schema,
        schema::PropertySchema const      &property,
        EditorPropertyPresentation const  &presentation
    );

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_BINDING_RESOLVER_HPP
