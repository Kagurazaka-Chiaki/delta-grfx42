#include "editor/imgui/inspectors/property_schema_inspector_access.hpp"

#include "scene/schema_world_adapter.hpp"

#include <string>
#include <variant>

#include "schema/component.hpp"
#include "schema/property.hpp"
#include "schema/runtime/registry.hpp"

namespace delta::grfx::editor::imgui {
    namespace {

        [[nodiscard]] schema::PropertySchema const *findProperty(
            schema::ComponentSchema const &component_schema,
            std::string_view               id
        ) noexcept {
            for (schema::PropertySchema const &property: component_schema.properties) {
                if (property.id == id) {
                    return &property;
                }
            }
            return nullptr;
        }

    } // namespace

    bool propertyIsVisible(
        schema::SchemaRegistry const            &registry,
        schema::ComponentSchema const           &component_schema,
        schema::PropertySchema const            &property,
        scene::ScenePropertyAccessContext const &access
    ) {
        if (property.edit_policy == schema::PropertyEditPolicy::Hidden) {
            return false;
        }

        schema::PropertyAccessContext const property_context = access.propertyContext();
        for (schema::VisibilityConditionDesc const &condition: property.visible_if) {
            schema::PropertySchema const *condition_property = findProperty(component_schema, condition.property_id);
            if (condition_property == nullptr) {
                return false;
            }

            schema::PropertyValue                value;
            schema::SchemaOperationOutcome const read_result =
                registry.readProperty(component_schema.id, condition_property->id, property_context, value);
            if (!core::ok(read_result.status)) {
                return false;
            }

            if (auto const *enum_value = std::get_if<schema::EnumValue>(&value)) {
                if (enum_value->id != condition.equals) {
                    return false;
                }
                continue;
            }
            if (auto const *string_value = std::get_if<std::string>(&value)) {
                if (*string_value != condition.equals) {
                    return false;
                }
                continue;
            }
            return false;
        }

        return true;
    }

} // namespace delta::grfx::editor::imgui
