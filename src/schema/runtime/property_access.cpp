#include "schema/runtime/property_access.hpp"

#include "core/type_id.hpp"
#include "math/reflection.hpp" // IWYU pragma: keep
#include "math/vector.hpp"

#include <string>
#include <utility>
#include <variant>

#include "schema/runtime/operation_result.hpp"

namespace delta::grfx::schema {
    namespace {

        [[nodiscard]] AccessStatus typeMismatch(std::string message) {
            return core::fail(AccessErrorCode::TypeMismatch, std::move(message));
        }

        [[nodiscard]] bool hasUriScheme(std::string const &uri, std::string_view scheme) {
            std::string const prefix = std::string{scheme} + "://";
            return uri.starts_with(prefix);
        }

    } // namespace

    core::FieldInfo const *resolveReflectedField(
        core::TypeInfo const &type_info,
        PropertySchema const &property
    ) noexcept {
        if (property.field_path.empty()) {
            return nullptr;
        }
        return core::findField(type_info, property.field_path);
    }

    AccessStatus validatePropertyValue(PropertySchema const &property, PropertyValue const &value) {
        if (property.edit_policy != PropertyEditPolicy::ReadWrite) {
            return core::fail(AccessErrorCode::Readonly, "Property is readonly.");
        }

        switch (property.value_kind) {
            case PropertyValueKind::Bool:
                if (!std::holds_alternative<bool>(value)) {
                    return typeMismatch("Expected bool value.");
                }
                return core::success<AccessErrorCode>();
            case PropertyValueKind::Int:
                if (!std::holds_alternative<core::i64>(value)) {
                    return typeMismatch("Expected int value.");
                }
                return core::success<AccessErrorCode>();
            case PropertyValueKind::Float: {
                auto const *float_value = std::get_if<core::f32>(&value);
                if (float_value == nullptr) {
                    return typeMismatch("Expected float value.");
                }
                if (property.numeric_range.has_min && *float_value < property.numeric_range.min) {
                    return core::fail(AccessErrorCode::ValidationFailed, "Float value is below the minimum.");
                }
                if (property.numeric_range.has_max && *float_value > property.numeric_range.max) {
                    return core::fail(AccessErrorCode::ValidationFailed, "Float value is above the maximum.");
                }
                return core::success<AccessErrorCode>();
            }
            case PropertyValueKind::Vec3:
                if (!std::holds_alternative<Vec3Value>(value)) {
                    return typeMismatch("Expected Vec3 value.");
                }
                return core::success<AccessErrorCode>();
            case PropertyValueKind::Color3:
                if (!std::holds_alternative<Color3Value>(value)) {
                    return typeMismatch("Expected Color3 value.");
                }
                return core::success<AccessErrorCode>();
            case PropertyValueKind::String:
            case PropertyValueKind::Text:
                if (!std::holds_alternative<std::string>(value)) {
                    return typeMismatch("Expected string value.");
                }
                return core::success<AccessErrorCode>();
            case PropertyValueKind::Enum: {
                auto const *enum_value = std::get_if<EnumValue>(&value);
                if (enum_value == nullptr) {
                    return typeMismatch("Expected enum value.");
                }
                for (EnumOptionDesc const &option: property.enum_options) {
                    if (option.id == enum_value->id) {
                        return core::success<AccessErrorCode>();
                    }
                }
                return core::fail(AccessErrorCode::ValidationFailed, "Enum value is not allowed.");
            }
            case PropertyValueKind::AssetRef: {
                auto const *asset_ref = std::get_if<AssetRefValue>(&value);
                if (asset_ref == nullptr) {
                    return typeMismatch("Expected asset ref value.");
                }
                if (!property.asset_constraint.uri_scheme.empty() &&
                    !hasUriScheme(asset_ref->uri, property.asset_constraint.uri_scheme)) {
                    return core::fail(AccessErrorCode::ValidationFailed, "Asset URI scheme is not allowed.");
                }
                return core::success<AccessErrorCode>();
            }
        }

        return core::fail(AccessErrorCode::Unknown, "Unhandled property value kind.");
    }

    SchemaOperationOutcome readReflectedProperty(
        core::TypeInfo const        &type_info,
        PropertySchema const        &property,
        PropertyAccessContext const &context,
        PropertyValue               &out_value
    ) {
        if (context.read_object.object == nullptr) {
            return operation(core::fail(AccessErrorCode::InvalidObject, "Object pointer is null."));
        }

        core::FieldInfo const *field = resolveReflectedField(type_info, property);
        if (field == nullptr) {
            return operation(core::fail(AccessErrorCode::PropertyNotFound, "Reflected field was not found."));
        }

        void const *field_address = core::fieldAddress(context.read_object.object, *field);
        if (field_address == nullptr) {
            return operation(core::fail(AccessErrorCode::InvalidObject, "Reflected field address is null."));
        }
        switch (property.value_kind) {
            case PropertyValueKind::Bool:
                if (field->type_id != core::typeId<bool>()) {
                    return operation(typeMismatch("Expected bool field."));
                }
                out_value = *static_cast<bool const *>(field_address);
                return operation(core::success<AccessErrorCode>());
            case PropertyValueKind::Float:
                if (field->type_id != core::typeId<float>()) {
                    return operation(typeMismatch("Expected float field."));
                }
                out_value = *static_cast<float const *>(field_address);
                return operation(core::success<AccessErrorCode>());
            case PropertyValueKind::Vec3:
                if (field->type_id != core::typeId<math::Vec3>()) {
                    return operation(typeMismatch("Expected Vec3 field."));
                }
                {
                    math::Vec3 const &typed_value = *static_cast<math::Vec3 const *>(field_address);
                    out_value                     = Vec3Value{typed_value.x, typed_value.y, typed_value.z};
                }
                return operation(core::success<AccessErrorCode>());
            case PropertyValueKind::Color3:
                if (field->type_id != core::typeId<math::Vec3>()) {
                    return operation(typeMismatch("Expected Vec3 color field."));
                }
                {
                    math::Vec3 const &typed_value = *static_cast<math::Vec3 const *>(field_address);
                    out_value                     = Color3Value{typed_value.x, typed_value.y, typed_value.z};
                }
                return operation(core::success<AccessErrorCode>());
            case PropertyValueKind::String:
            case PropertyValueKind::Text:
                if (field->type_id != core::typeId<std::string>()) {
                    return operation(typeMismatch("Expected string field."));
                }
                out_value = *static_cast<std::string const *>(field_address);
                return operation(core::success<AccessErrorCode>());
            case PropertyValueKind::Int:
            case PropertyValueKind::Enum:
            case PropertyValueKind::AssetRef:
                return operation(core::fail(AccessErrorCode::Unsupported, "Reflected read is unsupported for this value kind."));
        }

        return operation(core::fail(AccessErrorCode::Unknown, "Unhandled property value kind."));
    }

    SchemaOperationOutcome writeReflectedProperty(
        core::TypeInfo const  &type_info,
        PropertySchema const  &property,
        PropertyAccessContext &context,
        PropertyValue const   &value
    ) {
        if (context.write_object.object == nullptr) {
            return operation(core::fail(AccessErrorCode::InvalidObject, "Object pointer is null."));
        }

        AccessStatus const validation = validatePropertyValue(property, value);
        if (!core::ok(validation)) {
            return operation(validation);
        }

        core::FieldInfo const *field = resolveReflectedField(type_info, property);
        if (field == nullptr) {
            return operation(core::fail(AccessErrorCode::PropertyNotFound, "Reflected field was not found."));
        }

        PropertyValue before_value;
        bool          can_compare = false;
        if (context.read_object.object != nullptr) {
            SchemaOperationOutcome const read_result = readReflectedProperty(type_info, property, context, before_value);
            can_compare                              = core::ok(read_result.status);
        }

        void *field_address = core::fieldAddress(context.write_object.object, *field);
        if (field_address == nullptr) {
            return operation(core::fail(AccessErrorCode::InvalidObject, "Reflected field address is null."));
        }
        switch (property.value_kind) {
            case PropertyValueKind::Bool:
                if (field->type_id != core::typeId<bool>()) {
                    return operation(typeMismatch("Expected bool field."));
                }
                *static_cast<bool *>(field_address) = std::get<bool>(value);
                return operation(core::success<AccessErrorCode>(), !can_compare || before_value != value);
            case PropertyValueKind::Float:
                if (field->type_id != core::typeId<float>()) {
                    return operation(typeMismatch("Expected float field."));
                }
                *static_cast<float *>(field_address) = std::get<core::f32>(value);
                return operation(core::success<AccessErrorCode>(), !can_compare || before_value != value);
            case PropertyValueKind::Vec3:
                if (field->type_id != core::typeId<math::Vec3>()) {
                    return operation(typeMismatch("Expected Vec3 field."));
                }
                {
                    Vec3Value const &typed_value = std::get<Vec3Value>(value);
                    *static_cast<math::Vec3 *>(field_address) =
                        math::Vec3{typed_value.x, typed_value.y, typed_value.z};
                }
                return operation(core::success<AccessErrorCode>(), !can_compare || before_value != value);
            case PropertyValueKind::Color3:
                if (field->type_id != core::typeId<math::Vec3>()) {
                    return operation(typeMismatch("Expected Vec3 color field."));
                }
                {
                    Color3Value const &typed_value = std::get<Color3Value>(value);
                    *static_cast<math::Vec3 *>(field_address) =
                        math::Vec3{typed_value.r, typed_value.g, typed_value.b};
                }
                return operation(core::success<AccessErrorCode>(), !can_compare || before_value != value);
            case PropertyValueKind::String:
            case PropertyValueKind::Text:
                if (field->type_id != core::typeId<std::string>()) {
                    return operation(typeMismatch("Expected string field."));
                }
                *static_cast<std::string *>(field_address) = std::get<std::string>(value);
                return operation(core::success<AccessErrorCode>(), !can_compare || before_value != value);
            case PropertyValueKind::Int:
            case PropertyValueKind::Enum:
            case PropertyValueKind::AssetRef:
                return operation(core::fail(AccessErrorCode::Unsupported, "Reflected write is unsupported for this value kind."));
        }

        return operation(core::fail(AccessErrorCode::Unknown, "Unhandled property value kind."));
    }

    SchemaOperationOutcome readProperty(
        core::TypeInfo const        &type_info,
        PropertySchema const        &property,
        PropertyAccessContext const &context,
        PropertyValue               &out_value
    ) {
        if (property.edit_policy == PropertyEditPolicy::Hidden) {
            return operation(core::fail(AccessErrorCode::Unsupported, "Property is hidden."));
        }
        if (property.accessor.read != nullptr) {
            return property.accessor.read(context, out_value);
        }
        if (property.binding_kind == PropertyBindingKind::ReflectedPath) {
            return readReflectedProperty(type_info, property, context, out_value);
        }
        return operation(core::fail(AccessErrorCode::Unsupported, "Property has no read accessor."));
    }

    SchemaOperationOutcome writeProperty(
        core::TypeInfo const  &type_info,
        PropertySchema const  &property,
        PropertyAccessContext &context,
        PropertyValue const   &value
    ) {
        AccessStatus const validation = validatePropertyValue(property, value);
        if (!core::ok(validation)) {
            return operation(validation);
        }
        if (property.accessor.write != nullptr) {
            return property.accessor.write(context, value);
        }
        if (property.binding_kind == PropertyBindingKind::ReflectedPath) {
            return writeReflectedProperty(type_info, property, context, value);
        }
        return operation(core::fail(AccessErrorCode::Unsupported, "Property has no write accessor."));
    }

    SchemaOperationOutcome resetProperty(
        core::TypeInfo const &,
        PropertySchema const  &property,
        PropertyAccessContext &context
    ) {
        if (property.accessor.reset == nullptr) {
            return operation(core::fail(AccessErrorCode::Unsupported, "Property has no reset accessor."));
        }
        return property.accessor.reset(context);
    }

} // namespace delta::grfx::schema
