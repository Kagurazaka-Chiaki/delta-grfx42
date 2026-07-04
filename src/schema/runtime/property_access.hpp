#ifndef DELTA_GRFX_SCHEMA_RUNTIME_PROPERTY_ACCESS_HPP
#define DELTA_GRFX_SCHEMA_RUNTIME_PROPERTY_ACCESS_HPP

#include "core/reflection.hpp"

#include "schema/error.hpp"
#include "schema/property.hpp"
#include "schema/runtime/operation_result.hpp"
#include "schema/value.hpp"

namespace delta::grfx::schema {

    [[nodiscard]] core::FieldInfo const *resolveReflectedField(
        core::TypeInfo const &type_info,
        PropertySchema const &property
    ) noexcept;

    [[nodiscard]] AccessStatus validatePropertyValue(PropertySchema const &property, PropertyValue const &value);

    [[nodiscard]] SchemaOperationOutcome readReflectedProperty(
        core::TypeInfo const        &type_info,
        PropertySchema const        &property,
        PropertyAccessContext const &context,
        PropertyValue               &out_value
    );

    [[nodiscard]] SchemaOperationOutcome writeReflectedProperty(
        core::TypeInfo const  &type_info,
        PropertySchema const  &property,
        PropertyAccessContext &context,
        PropertyValue const   &value
    );

    [[nodiscard]] SchemaOperationOutcome readProperty(
        core::TypeInfo const        &type_info,
        PropertySchema const        &property,
        PropertyAccessContext const &context,
        PropertyValue               &out_value
    );

    [[nodiscard]] SchemaOperationOutcome writeProperty(
        core::TypeInfo const  &type_info,
        PropertySchema const  &property,
        PropertyAccessContext &context,
        PropertyValue const   &value
    );

    [[nodiscard]] SchemaOperationOutcome resetProperty(
        core::TypeInfo const  &type_info,
        PropertySchema const  &property,
        PropertyAccessContext &context
    );

} // namespace delta::grfx::schema

#endif // DELTA_GRFX_SCHEMA_RUNTIME_PROPERTY_ACCESS_HPP
