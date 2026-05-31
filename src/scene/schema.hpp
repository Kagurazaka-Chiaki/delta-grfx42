#ifndef DELTA_GRFX_SCENE_SCHEMA_HPP
#define DELTA_GRFX_SCENE_SCHEMA_HPP

#include <optional>
#include <string_view>
#include <vector>

#include "schema/component.hpp"

namespace delta::grfx::schema {
    class SchemaRegistry;
}

namespace delta::grfx::scene {

    enum class SceneComponentKind {
        Identity,
        Transform,
        Hierarchy,
        Extension,
    };

    // ComponentSchema 是 scene component 的最小机器可读契约。
    // 它描述组件类型、可暴露属性和编辑策略；具体 UI 呈现仍由 editor 层决定。
    struct ComponentSchema {
        SceneComponentKind      kind;
        schema::ComponentSchema contract;
        bool                    editable  = true;
        bool                    removable = true;
    };

    class SceneComponentRegistry;

    [[nodiscard]] std::vector<ComponentSchema>   componentSchemas(SceneComponentRegistry const &registry);
    [[nodiscard]] std::optional<ComponentSchema> componentSchema(
        SceneComponentRegistry const &registry,
        SceneComponentKind            kind
    ) noexcept;
    [[nodiscard]] std::optional<ComponentSchema> componentSchema(
        SceneComponentRegistry const &registry,
        std::string_view              component_id
    ) noexcept;
    [[nodiscard]] std::string_view componentKindName(
        SceneComponentRegistry const &registry,
        SceneComponentKind            kind
    ) noexcept;
    void registerComponentSchemas(schema::SchemaRegistry &schema_registry, SceneComponentRegistry const &registry);

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_SCHEMA_HPP
