#ifndef DELTA_GRFX_SCHEMA_DEFINITION_FIELD_BUILDER_HPP
#define DELTA_GRFX_SCHEMA_DEFINITION_FIELD_BUILDER_HPP

#include <span>
#include <string_view>

#include "schema/property.hpp"
#include "schema/property_lens.hpp"
#include "schema/property_value_traits.hpp"

namespace delta::grfx::schema {
    namespace detail {

        template<typename ValueT>
        [[nodiscard]] constexpr PropertyUiControl resolvedFieldUiControl(PropertyUiControl control) noexcept {
            if (control == PropertyUiControl::Default) {
                return PropertyValueTraits<ValueT>::default_control;
            }
            return control;
        }

    } // namespace detail

    template<typename BindingT>
    class FieldBuilder {
      public:
        using Value = typename BindingT::Value;

        explicit constexpr FieldBuilder(std::string_view id) noexcept {
            property_.id           = id;
            property_.value_kind   = PropertyValueTraits<Value>::value_kind;
            property_.edit_policy  = PropertyEditPolicy::ReadWrite;
            property_.binding_kind = PropertyBindingKind::Custom;
            property_.accessor     = lensAccessor<BindingT>();
        }

        [[nodiscard]] constexpr FieldBuilder ui(
            std::string_view  group,
            std::string_view  label,
            int               order,
            PropertyUiControl control = PropertyUiControl::Default,
            std::string_view  tooltip = {}
        ) const noexcept {
            FieldBuilder builder = *this;
            control              = detail::resolvedFieldUiControl<Value>(control);
            builder.property_.ui =
                PropertyUiDesc{.group = group, .label = label, .tooltip = tooltip, .control = control, .order = order};
            return builder;
        }

        [[nodiscard]] constexpr FieldBuilder readonly() const noexcept {
            FieldBuilder builder          = *this;
            builder.property_.edit_policy = PropertyEditPolicy::Readonly;
            return builder;
        }

        [[nodiscard]] constexpr FieldBuilder derived() const noexcept {
            FieldBuilder builder           = *this;
            builder.property_.binding_kind = PropertyBindingKind::Derived;
            return builder;
        }

        [[nodiscard]] constexpr FieldBuilder editPolicy(PropertyEditPolicy edit_policy) const noexcept {
            FieldBuilder builder          = *this;
            builder.property_.edit_policy = edit_policy;
            return builder;
        }

        [[nodiscard]] constexpr FieldBuilder bindingKind(PropertyBindingKind binding_kind) const noexcept {
            FieldBuilder builder           = *this;
            builder.property_.binding_kind = binding_kind;
            return builder;
        }

        [[nodiscard]] constexpr FieldBuilder asset(AssetConstraintDesc constraint) const noexcept {
            FieldBuilder builder               = *this;
            builder.property_.asset_constraint = constraint;
            return builder;
        }

        [[nodiscard]] constexpr FieldBuilder enumOptions(std::span<EnumOptionDesc const> options) const noexcept {
            FieldBuilder builder           = *this;
            builder.property_.enum_options = options;
            return builder;
        }

        [[nodiscard]] constexpr FieldBuilder visibleIf(
            std::span<VisibilityConditionDesc const> conditions
        ) const noexcept {
            FieldBuilder builder         = *this;
            builder.property_.visible_if = conditions;
            return builder;
        }

        [[nodiscard]] constexpr FieldBuilder numericRange(NumericRangeDesc range) const noexcept {
            FieldBuilder builder            = *this;
            builder.property_.numeric_range = range;
            return builder;
        }

        [[nodiscard]] constexpr PropertySchema build() const noexcept {
            return property_;
        }

      private:
        PropertySchema property_{};
    };

    template<typename BindingT>
    [[nodiscard]] constexpr FieldBuilder<BindingT> field(std::string_view id) noexcept {
        return FieldBuilder<BindingT>{id};
    }

    template<typename ValueT>
    class ReflectedFieldBuilder {
      public:
        constexpr ReflectedFieldBuilder(std::string_view id, std::string_view field_path) noexcept {
            property_.id           = id;
            property_.value_kind   = PropertyValueTraits<ValueT>::value_kind;
            property_.edit_policy  = PropertyEditPolicy::ReadWrite;
            property_.binding_kind = PropertyBindingKind::ReflectedPath;
            property_.field_path   = field_path;
        }

        [[nodiscard]] constexpr ReflectedFieldBuilder ui(
            std::string_view  group,
            std::string_view  label,
            int               order,
            PropertyUiControl control = PropertyUiControl::Default,
            std::string_view  tooltip = {}
        ) const noexcept {
            ReflectedFieldBuilder builder = *this;
            control                       = detail::resolvedFieldUiControl<ValueT>(control);
            builder.property_.ui =
                PropertyUiDesc{.group = group, .label = label, .tooltip = tooltip, .control = control, .order = order};
            return builder;
        }

        [[nodiscard]] constexpr ReflectedFieldBuilder readonly() const noexcept {
            ReflectedFieldBuilder builder = *this;
            builder.property_.edit_policy = PropertyEditPolicy::Readonly;
            return builder;
        }

        [[nodiscard]] constexpr ReflectedFieldBuilder editPolicy(PropertyEditPolicy edit_policy) const noexcept {
            ReflectedFieldBuilder builder = *this;
            builder.property_.edit_policy = edit_policy;
            return builder;
        }

        [[nodiscard]] constexpr ReflectedFieldBuilder visibleIf(
            std::span<VisibilityConditionDesc const> conditions
        ) const noexcept {
            ReflectedFieldBuilder builder = *this;
            builder.property_.visible_if  = conditions;
            return builder;
        }

        [[nodiscard]] constexpr ReflectedFieldBuilder numericRange(NumericRangeDesc range) const noexcept {
            ReflectedFieldBuilder builder   = *this;
            builder.property_.numeric_range = range;
            return builder;
        }

        [[nodiscard]] constexpr PropertySchema build() const noexcept {
            return property_;
        }

      private:
        PropertySchema property_{};
    };

    template<typename ValueT>
    [[nodiscard]] constexpr ReflectedFieldBuilder<ValueT> reflectedField(
        std::string_view id,
        std::string_view field_path
    ) noexcept {
        return ReflectedFieldBuilder<ValueT>{id, field_path};
    }

} // namespace delta::grfx::schema

#endif // DELTA_GRFX_SCHEMA_DEFINITION_FIELD_BUILDER_HPP
