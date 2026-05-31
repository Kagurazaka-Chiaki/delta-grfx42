#ifndef DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_INSPECTOR_ACCESS_HPP
#define DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_INSPECTOR_ACCESS_HPP

#include "schema/value.hpp"

namespace delta::grfx::schema {
    struct ComponentSchema;
    struct PropertySchema;
    class SchemaRegistry;
} // namespace delta::grfx::schema

namespace delta::grfx::scene {
    class ScenePropertyAccessContext;
}

namespace delta::grfx::editor::imgui {

    [[nodiscard]] bool propertyIsVisible(
        schema::SchemaRegistry const            &registry,
        schema::ComponentSchema const           &component_schema,
        schema::PropertySchema const            &property,
        scene::ScenePropertyAccessContext const &access
    );

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_INSPECTOR_ACCESS_HPP
