#ifndef DELTA_GRFX_SCHEMA_ACTION_HPP
#define DELTA_GRFX_SCHEMA_ACTION_HPP

#include <string_view>

#include "schema/property.hpp"

namespace delta::grfx::schema {

    using ActionInvokeFn = SchemaOperationOutcome (*)(PropertyAccessContext &context);

    struct ActionUiDesc {
        std::string_view group;
        std::string_view label;
        std::string_view tooltip;
        int              order = 0;
    };

    struct ActionSchema {
        std::string_view id;
        ActionUiDesc     ui;
        std::string_view command_id;
        ActionInvokeFn   invoke = nullptr;
    };

} // namespace delta::grfx::schema

#endif // DELTA_GRFX_SCHEMA_ACTION_HPP
