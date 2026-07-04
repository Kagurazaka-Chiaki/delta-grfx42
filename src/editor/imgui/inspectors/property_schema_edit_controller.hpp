#ifndef DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_EDIT_CONTROLLER_HPP
#define DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_EDIT_CONTROLLER_HPP

#include "editor/imgui/inspectors/property_handle.hpp"
#include "editor/imgui/inspectors/property_schema_inspector_result.hpp"
#include "scene/entity.hpp"

#include <optional>
#include <string>

#include "schema/value.hpp"

namespace delta::grfx::scene {
    class ScenePropertyAccessContext;
    class World;
} // namespace delta::grfx::scene

namespace delta::grfx::schema {
    class SchemaRegistry;
} // namespace delta::grfx::schema

namespace delta::grfx::editor::imgui {

    struct PropertyInteraction;
    struct EditorPropertyPresentation;

    // Property 编辑事务控制器。
    // 它是 Inspector 持久化 mutation 的唯一入口：负责 begin、preview、commit、cancel，
    // 并把用户交互转换成可进入 command/undo 系统的 before/after edit result。
    // Drawer 和 PropertyHandle 都不允许绕过它直接写 component 或提交 world。
    class EditorPropertyEditController {
      public:
        void apply(
            schema::SchemaRegistry const      &registry,
            scene::ScenePropertyAccessContext &access,
            PropertyHandle const              &handle,
            PropertyInteraction const         &interaction,
            scene::World                      &world,
            scene::EntityId                    entity,
            EditorComponentEditReport         &result
        );

        void clear();
        void cancel(
            schema::SchemaRegistry const      &registry,
            scene::ScenePropertyAccessContext &access,
            PropertyHandle const              &handle,
            scene::World                      &world
        );

      private:
        void beginEdit(
            scene::EntityId       entity,
            PropertyHandle const &handle,
            schema::PropertyValue before_value
        );

        void finishEdit(
            schema::SchemaRegistry const      &registry,
            scene::ScenePropertyAccessContext &access,
            PropertyHandle const              &handle,
            scene::World                      &world,
            scene::EntityId                    entity,
            EditorComponentEditReport         &result
        );

        [[nodiscard]] bool commitImmediate(
            schema::SchemaRegistry const      &registry,
            scene::ScenePropertyAccessContext &access,
            PropertyHandle const              &handle,
            scene::World                      &world,
            schema::PropertyValue const       &edited_value,
            EditorComponentEditReport         &result
        );

        [[nodiscard]] bool commitLive(
            schema::SchemaRegistry const      &registry,
            scene::ScenePropertyAccessContext &access,
            PropertyHandle const              &handle,
            scene::World                      &world,
            schema::PropertyValue const       &edited_value,
            EditorComponentEditReport         &result
        );

        std::optional<scene::EntityId>       edit_entity_;
        std::string                          edit_component_id_;
        std::string                          edit_property_id_;
        std::optional<schema::PropertyValue> edit_start_value_;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_EDIT_CONTROLLER_HPP
