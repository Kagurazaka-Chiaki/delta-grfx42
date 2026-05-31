#ifndef DELTA_GRFX_SCHEMA_PROPERTY_LENS_HPP
#define DELTA_GRFX_SCHEMA_PROPERTY_LENS_HPP

#include <string>
#include <utility>

#include "schema/property.hpp"
#include "schema/property_value_traits.hpp"
#include "schema/runtime/operation_result.hpp"
#include "schema/value.hpp"

namespace delta::grfx::schema {

    template<typename ComponentT>
    [[nodiscard]] ComponentT const *readObject(PropertyAccessContext const &context) noexcept {
        return static_cast<ComponentT const *>(context.read_object.object);
    }

    template<typename ComponentT>
    [[nodiscard]] ComponentT *writeObject(PropertyAccessContext &context) noexcept {
        return static_cast<ComponentT *>(context.write_object.object);
    }

    template<typename ValueT>
    [[nodiscard]] ValueT const *valueAs(PropertyValue const &value) noexcept {
        return propertyValueAs<ValueT>(value);
    }

    template<typename ValueT>
    struct PropertyLensReadResult {
        AccessStatus status;
        ValueT       value{};
    };

    template<typename ValueT>
    [[nodiscard]] PropertyLensReadResult<ValueT> propertyLensReadOk(ValueT value) {
        return PropertyLensReadResult<ValueT>{.status = core::success<AccessErrorCode>(), .value = std::move(value)};
    }

    template<typename ValueT>
    [[nodiscard]] PropertyLensReadResult<ValueT> propertyLensReadFail(AccessErrorCode code, std::string message) {
        return PropertyLensReadResult<ValueT>{.status = core::fail(code, std::move(message)), .value = ValueT{}};
    }

    template<typename ValueT>
    struct PropertyValueCodec {
        [[nodiscard]] static PropertyValue encode(ValueT value) {
            return PropertyValueTraits<ValueT>::encode(std::move(value));
        }

        [[nodiscard]] static ValueT const *decode(PropertyValue const &value) noexcept {
            return PropertyValueTraits<ValueT>::decode(value);
        }
    };

    // Typed PropertyLens 是 schema runtime 的编译期读写协议。
    // LensT 负责领域语义，Binding 负责把它擦除成 PropertyAccessorDesc。
    template<typename OwnerT, auto MemberPtr, typename LensT>
    struct MemberPropertyLensBinding {
        using Owner = OwnerT;
        using Value = typename LensT::Value;

        static constexpr bool kWritable = LensT::kWritable;

        [[nodiscard]] static PropertyLensReadResult<Value> read(Owner const &owner) {
            return LensT::read(owner.*MemberPtr);
        }

        [[nodiscard]] static SchemaOperationResult write(Owner &owner, Value const &value) {
            return LensT::write(owner.*MemberPtr, value);
        }
    };

    template<typename OwnerT, typename LensT>
    struct ObjectPropertyLensBinding {
        using Owner = OwnerT;
        using Value = typename LensT::Value;

        static constexpr bool kWritable = LensT::kWritable;

        [[nodiscard]] static PropertyLensReadResult<Value> read(Owner const &owner) {
            return LensT::read(owner);
        }

        [[nodiscard]] static SchemaOperationResult write(Owner &owner, Value const &value) {
            return LensT::write(owner, value);
        }
    };

    template<typename BindingT>
    [[nodiscard]] SchemaOperationResult readLensProperty(
        PropertyAccessContext const &context,
        PropertyValue               &out_value
    ) {
        auto const *object = readObject<typename BindingT::Owner>(context);
        if (object == nullptr) {
            return invalidObjectOperation();
        }

        PropertyLensReadResult<typename BindingT::Value> const result = BindingT::read(*object);
        if (!core::ok(result.status)) {
            return operation(result.status);
        }

        out_value = PropertyValueCodec<typename BindingT::Value>::encode(result.value);
        return operationOk();
    }

    template<typename BindingT>
    [[nodiscard]] SchemaOperationResult writeLensProperty(
        PropertyAccessContext &context,
        PropertyValue const   &value
    ) {
        auto *object = writeObject<typename BindingT::Owner>(context);
        if (object == nullptr) {
            return invalidObjectOperation();
        }

        auto const *decoded_value = PropertyValueCodec<typename BindingT::Value>::decode(value);
        if (decoded_value == nullptr) {
            return typeMismatchOperation("Property value does not match binding value type.");
        }

        return BindingT::write(*object, *decoded_value);
    }

    template<typename BindingT>
    [[nodiscard]] constexpr PropertyAccessorDesc lensAccessor() noexcept {
        PropertyAccessorDesc accessor{};
        accessor.read = readLensProperty<BindingT>;
        if constexpr (BindingT::kWritable) {
            accessor.write = writeLensProperty<BindingT>;
        }
        return accessor;
    }

} // namespace delta::grfx::schema

#endif // DELTA_GRFX_SCHEMA_PROPERTY_LENS_HPP
