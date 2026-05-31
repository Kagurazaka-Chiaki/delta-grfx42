#include "editor/imgui/inspectors/property_binding_resolver.hpp"

#include "scene/schema.hpp"
#include "scene/schema_world_adapter.hpp"

#include "schema/component.hpp"
#include "schema/runtime/registry.hpp"

namespace delta::grfx::editor::imgui {

    PropertyHandle resolvePropertyHandle(
        schema::SchemaRegistry const      &registry,
        scene::ScenePropertyAccessContext &access,
        scene::ComponentSchema const      &component_schema,
        schema::PropertySchema const      &property,
        EditorPropertyPresentation const  &presentation
    ) {
        if (!access.valid()) {
            return PropertyHandle::invalid(access.status());
        }
        if (component_schema.contract.id.empty() || property.id.empty()) {
            return PropertyHandle::invalid(core::fail(schema::AccessErrorCode::PropertyNotFound, "Property schema id is empty."));
        }
        if (registry.findProperty(component_schema.contract.id, property.id) == nullptr) {
            return PropertyHandle::invalid(core::fail(schema::AccessErrorCode::PropertyNotFound, "Property schema was not found."));
        }

        return PropertyHandle{registry, access, component_schema.contract, property, presentation};
    }

} // namespace delta::grfx::editor::imgui
