#ifndef DELTA_GRFX_SCHEMA_DEFINITION_PROPERTY_BINDING_HPP
#define DELTA_GRFX_SCHEMA_DEFINITION_PROPERTY_BINDING_HPP

#include <string>
#include <utility>

#include "schema/property_lens.hpp"

namespace delta::grfx::schema {

    template<typename ValueT>
    using BindingReadResult = PropertyLensReadResult<ValueT>;

    template<typename ValueT>
    [[nodiscard]] BindingReadResult<ValueT> bindingReadOk(ValueT value) {
        return propertyLensReadOk(std::move(value));
    }

    template<typename ValueT>
    [[nodiscard]] BindingReadResult<ValueT> bindingReadFail(AccessErrorCode code, std::string message) {
        return propertyLensReadFail<ValueT>(code, std::move(message));
    }

    template<typename OwnerT, auto MemberPtr, typename LensT>
    using MemberLensBinding = MemberPropertyLensBinding<OwnerT, MemberPtr, LensT>;

    template<typename OwnerT, typename LensT>
    using ObjectLensBinding = ObjectPropertyLensBinding<OwnerT, LensT>;

    template<typename BindingT>
    [[nodiscard]] constexpr PropertyAccessorDesc boundAccessor() noexcept {
        return lensAccessor<BindingT>();
    }

} // namespace delta::grfx::schema

#endif // DELTA_GRFX_SCHEMA_DEFINITION_PROPERTY_BINDING_HPP
