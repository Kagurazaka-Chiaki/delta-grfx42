#ifndef DELTA_GRFX_SCHEMA_RUNTIME_REGISTRY_HPP
#define DELTA_GRFX_SCHEMA_RUNTIME_REGISTRY_HPP

#include <span>
#include <string_view>
#include <vector>

#include "schema/component.hpp"
#include "schema/error.hpp"
#include "schema/property.hpp"
#include "schema/runtime/operation_result.hpp"
#include "schema/value.hpp"

namespace delta::grfx::schema {

    // SchemaRegistry 是 schema contract 的动态入口，但不拥有 schema 内部字符串和 span。
    // 注册进来的 ComponentSchema 必须引用静态或更长生命周期的数据。
    class SchemaRegistry {
      public:
        [[nodiscard]] AccessStatus registerComponent(ComponentSchema const &component_schema);

        [[nodiscard]] std::span<ComponentSchema const> components() const noexcept;
        [[nodiscard]] ComponentSchema const           *findComponent(std::string_view component_id) const noexcept;
        [[nodiscard]] PropertySchema const            *findProperty(
            std::string_view component_id,
            std::string_view property_id
        ) const noexcept;
        [[nodiscard]] ActionSchema const *findAction(
            std::string_view component_id,
            std::string_view action_id
        ) const noexcept;

        [[nodiscard]] AccessStatus validatePropertyValue(
            std::string_view     component_id,
            std::string_view     property_id,
            PropertyValue const &value
        ) const;

        [[nodiscard]] SchemaOperationOutcome readProperty(
            std::string_view             component_id,
            std::string_view             property_id,
            PropertyAccessContext const &context,
            PropertyValue               &out_value
        ) const;

        [[nodiscard]] SchemaOperationOutcome writeProperty(
            std::string_view       component_id,
            std::string_view       property_id,
            PropertyAccessContext &context,
            PropertyValue const   &value
        ) const;

        [[nodiscard]] SchemaOperationOutcome resetProperty(
            std::string_view       component_id,
            std::string_view       property_id,
            PropertyAccessContext &context
        ) const;

        [[nodiscard]] SchemaOperationOutcome invokeAction(
            std::string_view       component_id,
            std::string_view       action_id,
            PropertyAccessContext &context
        ) const;

      private:
        std::vector<ComponentSchema> component_schemas_;
    };

} // namespace delta::grfx::schema

#endif // DELTA_GRFX_SCHEMA_RUNTIME_REGISTRY_HPP
