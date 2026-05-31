#ifndef DELTA_GRFX_SCHEMA_RUNTIME_OPERATION_RESULT_HPP
#define DELTA_GRFX_SCHEMA_RUNTIME_OPERATION_RESULT_HPP

#include "core/result.hpp"

#include <string>
#include <utility>

#include "schema/error.hpp"

namespace delta::grfx::schema {

    struct SchemaOperationResult {
        AccessStatus status;
        bool         changed = false;
    };

    [[nodiscard]] inline SchemaOperationResult operation(AccessStatus status, bool changed = false) {
        return SchemaOperationResult{.status = std::move(status), .changed = changed};
    }

    [[nodiscard]] inline SchemaOperationResult operationOk(bool changed = false) {
        return operation(core::success<AccessErrorCode>(), changed);
    }

    [[nodiscard]] inline SchemaOperationResult operationFail(AccessErrorCode code, std::string message) {
        return operation(core::fail(code, std::move(message)));
    }

    [[nodiscard]] inline SchemaOperationResult invalidObjectOperation() {
        return operationFail(AccessErrorCode::InvalidObject, "Object pointer is null.");
    }

    [[nodiscard]] inline SchemaOperationResult typeMismatchOperation(std::string message) {
        return operationFail(AccessErrorCode::TypeMismatch, std::move(message));
    }

    [[nodiscard]] inline SchemaOperationResult readonlyOperation() {
        return operationFail(AccessErrorCode::Readonly, "Property is readonly.");
    }

} // namespace delta::grfx::schema

#endif // DELTA_GRFX_SCHEMA_RUNTIME_OPERATION_RESULT_HPP
