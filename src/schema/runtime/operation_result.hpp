#ifndef DELTA_GRFX_SCHEMA_RUNTIME_OPERATION_RESULT_HPP
#define DELTA_GRFX_SCHEMA_RUNTIME_OPERATION_RESULT_HPP

#include "core/result.hpp"

#include <string>
#include <utility>

#include "schema/error.hpp"

namespace delta::grfx::schema {

    struct SchemaOperationOutcome {
        AccessStatus status;
        bool         changed = false;
    };

    [[nodiscard]] inline SchemaOperationOutcome operation(AccessStatus status, bool changed = false) {
        return SchemaOperationOutcome{.status = std::move(status), .changed = changed};
    }

    [[nodiscard]] inline SchemaOperationOutcome operationOk(bool changed = false) {
        return operation(core::success<AccessErrorCode>(), changed);
    }

    [[nodiscard]] inline SchemaOperationOutcome operationFail(AccessErrorCode code, std::string message) {
        return operation(core::fail(code, std::move(message)));
    }

    [[nodiscard]] inline SchemaOperationOutcome invalidObjectOperation() {
        return operationFail(AccessErrorCode::InvalidObject, "Object pointer is null.");
    }

    [[nodiscard]] inline SchemaOperationOutcome typeMismatchOperation(std::string message) {
        return operationFail(AccessErrorCode::TypeMismatch, std::move(message));
    }

    [[nodiscard]] inline SchemaOperationOutcome readonlyOperation() {
        return operationFail(AccessErrorCode::Readonly, "Property is readonly.");
    }

} // namespace delta::grfx::schema

#endif // DELTA_GRFX_SCHEMA_RUNTIME_OPERATION_RESULT_HPP
