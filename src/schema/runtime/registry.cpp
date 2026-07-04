#include "schema/runtime/registry.hpp"

#include <cstddef>
#include <string>

#include "schema/runtime/operation_result.hpp"
#include "schema/runtime/property_access.hpp"

namespace delta::grfx::schema {
    AccessStatus SchemaRegistry::registerComponent(ComponentSchema const &component_schema) {
        if (component_schema.id.empty()) {
            return core::fail(AccessErrorCode::ValidationFailed, "Component schema id is empty.");
        }
        if (findComponent(component_schema.id) != nullptr) {
            return core::fail(AccessErrorCode::ValidationFailed, "Component schema id is already registered.");
        }

        for (std::size_t index = 0; index < component_schema.properties.size(); ++index) {
            PropertySchema const &property = component_schema.properties[index];
            if (property.id.empty()) {
                return core::fail(AccessErrorCode::ValidationFailed, "Property schema id is empty.");
            }
            for (std::size_t other = index + 1U; other < component_schema.properties.size(); ++other) {
                if (property.id == component_schema.properties[other].id) {
                    return core::fail(AccessErrorCode::ValidationFailed, "Property schema id is duplicated.");
                }
            }
            for (ActionSchema const &action: component_schema.actions) {
                if (property.id == action.id) {
                    return core::fail(AccessErrorCode::ValidationFailed, "Property schema id duplicates an action id.");
                }
            }
        }

        for (std::size_t index = 0; index < component_schema.actions.size(); ++index) {
            ActionSchema const &action = component_schema.actions[index];
            if (action.id.empty()) {
                return core::fail(AccessErrorCode::ValidationFailed, "Action schema id is empty.");
            }
            for (std::size_t other = index + 1U; other < component_schema.actions.size(); ++other) {
                if (action.id == component_schema.actions[other].id) {
                    return core::fail(AccessErrorCode::ValidationFailed, "Action schema id is duplicated.");
                }
            }
        }

        component_schemas_.push_back(component_schema);
        return core::success<AccessErrorCode>();
    }

    std::span<ComponentSchema const> SchemaRegistry::components() const noexcept {
        return component_schemas_;
    }

    ComponentSchema const *SchemaRegistry::findComponent(std::string_view component_id) const noexcept {
        for (ComponentSchema const &component_schema: component_schemas_) {
            if (component_schema.id == component_id) {
                return &component_schema;
            }
        }
        return nullptr;
    }

    PropertySchema const *SchemaRegistry::findProperty(
        std::string_view component_id,
        std::string_view property_id
    ) const noexcept {
        ComponentSchema const *component_schema = findComponent(component_id);
        if (component_schema == nullptr) {
            return nullptr;
        }
        for (PropertySchema const &property: component_schema->properties) {
            if (property.id == property_id) {
                return &property;
            }
        }
        return nullptr;
    }

    ActionSchema const *SchemaRegistry::findAction(
        std::string_view component_id,
        std::string_view action_id
    ) const noexcept {
        ComponentSchema const *component_schema = findComponent(component_id);
        if (component_schema == nullptr) {
            return nullptr;
        }
        for (ActionSchema const &action: component_schema->actions) {
            if (action.id == action_id) {
                return &action;
            }
        }
        return nullptr;
    }

    AccessStatus SchemaRegistry::validatePropertyValue(
        std::string_view     component_id,
        std::string_view     property_id,
        PropertyValue const &value
    ) const {
        PropertySchema const *property = findProperty(component_id, property_id);
        if (property == nullptr) {
            return core::fail(AccessErrorCode::PropertyNotFound, "Property schema was not found.");
        }
        return schema::validatePropertyValue(*property, value);
    }

    SchemaOperationOutcome SchemaRegistry::readProperty(
        std::string_view             component_id,
        std::string_view             property_id,
        PropertyAccessContext const &context,
        PropertyValue               &out_value
    ) const {
        ComponentSchema const *component_schema = findComponent(component_id);
        if (component_schema == nullptr) {
            return operationFail(AccessErrorCode::PropertyNotFound, "Component schema was not found.");
        }
        PropertySchema const *property = findProperty(component_id, property_id);
        if (property == nullptr) {
            return operationFail(AccessErrorCode::PropertyNotFound, "Property schema was not found.");
        }
        return schema::readProperty(component_schema->type_info, *property, context, out_value);
    }

    SchemaOperationOutcome SchemaRegistry::writeProperty(
        std::string_view       component_id,
        std::string_view       property_id,
        PropertyAccessContext &context,
        PropertyValue const   &value
    ) const {
        ComponentSchema const *component_schema = findComponent(component_id);
        if (component_schema == nullptr) {
            return operationFail(AccessErrorCode::PropertyNotFound, "Component schema was not found.");
        }
        PropertySchema const *property = findProperty(component_id, property_id);
        if (property == nullptr) {
            return operationFail(AccessErrorCode::PropertyNotFound, "Property schema was not found.");
        }
        return schema::writeProperty(component_schema->type_info, *property, context, value);
    }

    SchemaOperationOutcome SchemaRegistry::resetProperty(
        std::string_view       component_id,
        std::string_view       property_id,
        PropertyAccessContext &context
    ) const {
        ComponentSchema const *component_schema = findComponent(component_id);
        if (component_schema == nullptr) {
            return operationFail(AccessErrorCode::PropertyNotFound, "Component schema was not found.");
        }
        PropertySchema const *property = findProperty(component_id, property_id);
        if (property == nullptr) {
            return operationFail(AccessErrorCode::PropertyNotFound, "Property schema was not found.");
        }
        return schema::resetProperty(component_schema->type_info, *property, context);
    }

    SchemaOperationOutcome SchemaRegistry::invokeAction(
        std::string_view       component_id,
        std::string_view       action_id,
        PropertyAccessContext &context
    ) const {
        ActionSchema const *action = findAction(component_id, action_id);
        if (action == nullptr) {
            return operationFail(AccessErrorCode::PropertyNotFound, "Action schema was not found.");
        }
        if (action->invoke == nullptr) {
            return operationFail(AccessErrorCode::Unsupported, "Action has no invoke callback.");
        }
        return action->invoke(context);
    }

} // namespace delta::grfx::schema
