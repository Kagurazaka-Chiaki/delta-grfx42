#ifndef DELTA_GRFX_SCHEMA_COMPONENT_HPP
#define DELTA_GRFX_SCHEMA_COMPONENT_HPP

#include "core/reflection.hpp"

#include <span>
#include <string_view>

#include "schema/action.hpp"
#include "schema/property.hpp"

namespace delta::grfx::schema {

    struct ComponentSchema {
        std::string_view id;
        std::string_view label;
        core::TypeInfo   type_info;

        std::span<PropertySchema const> properties;
        std::span<ActionSchema const>   actions;
    };

} // namespace delta::grfx::schema

#endif // DELTA_GRFX_SCHEMA_COMPONENT_HPP
