#ifndef DELTA_GRFX_SCHEMA_ERROR_HPP
#define DELTA_GRFX_SCHEMA_ERROR_HPP

#include "core/result.hpp"

namespace delta::grfx::schema {

    enum class AccessErrorCode {
        Unknown,
        PropertyNotFound,
        TypeMismatch,
        Readonly,
        InvalidObject,
        Unsupported,
        ValidationFailed,
    };

    using AccessStatus = core::BasicStatus<AccessErrorCode>;

} // namespace delta::grfx::schema

#endif // DELTA_GRFX_SCHEMA_ERROR_HPP
