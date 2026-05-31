#ifndef DELTA_GRFX_SCHEMA_DEFINITION_PROPERTY_BUILDER_HPP
#define DELTA_GRFX_SCHEMA_DEFINITION_PROPERTY_BUILDER_HPP

#include <span>
#include <string_view>

#include "schema/action.hpp"
#include "schema/definition/field_builder.hpp"
#include "schema/property.hpp"

namespace delta::grfx::schema {

    [[nodiscard]] constexpr PropertyUiDesc ui(
        std::string_view  group,
        std::string_view  label,
        PropertyUiControl control,
        int               order,
        std::string_view  tooltip = {}
    ) noexcept {
        return PropertyUiDesc{.group = group, .label = label, .tooltip = tooltip, .control = control, .order = order};
    }

    [[nodiscard]] constexpr ActionUiDesc actionUi(
        std::string_view group,
        std::string_view label,
        int              order,
        std::string_view tooltip = {}
    ) noexcept {
        return ActionUiDesc{.group = group, .label = label, .tooltip = tooltip, .order = order};
    }

    [[nodiscard]] constexpr AssetConstraintDesc assetConstraint(
        std::string_view asset_type,
        std::string_view uri_scheme = {}
    ) noexcept {
        AssetConstraintDesc constraint{};
        constraint.asset_type = asset_type;
        constraint.uri_scheme = uri_scheme;
        return constraint;
    }

    [[nodiscard]] constexpr PropertySchema reflectedProperty(
        std::string_view   id,
        PropertyValueKind  value_kind,
        std::string_view   field_path,
        PropertyUiDesc     ui_desc,
        PropertyEditPolicy edit_policy = PropertyEditPolicy::ReadWrite
    ) noexcept {
        PropertySchema property{};
        property.id           = id;
        property.value_kind   = value_kind;
        property.edit_policy  = edit_policy;
        property.binding_kind = PropertyBindingKind::ReflectedPath;
        property.field_path   = field_path;
        property.ui           = ui_desc;
        return property;
    }

    [[nodiscard]] constexpr PropertySchema customProperty(
        std::string_view     id,
        PropertyValueKind    value_kind,
        PropertyUiDesc       ui_desc,
        PropertyAccessorDesc accessor,
        PropertyEditPolicy   edit_policy  = PropertyEditPolicy::ReadWrite,
        PropertyBindingKind  binding_kind = PropertyBindingKind::Custom
    ) noexcept {
        PropertySchema property{};
        property.id           = id;
        property.value_kind   = value_kind;
        property.edit_policy  = edit_policy;
        property.binding_kind = binding_kind;
        property.ui           = ui_desc;
        property.accessor     = accessor;
        return property;
    }

    template<typename BindingT>
    [[nodiscard]] constexpr PropertySchema boundProperty(
        std::string_view    id,
        PropertyValueKind   value_kind,
        PropertyUiDesc      ui_desc,
        PropertyEditPolicy  edit_policy  = PropertyEditPolicy::ReadWrite,
        PropertyBindingKind binding_kind = PropertyBindingKind::Custom
    ) noexcept {
        return customProperty(id, value_kind, ui_desc, lensAccessor<BindingT>(), edit_policy, binding_kind);
    }

    template<typename BindingT>
    [[nodiscard]] constexpr PropertySchema boundField(
        std::string_view    id,
        PropertyUiDesc      ui_desc,
        PropertyEditPolicy  edit_policy  = PropertyEditPolicy::ReadWrite,
        PropertyBindingKind binding_kind = PropertyBindingKind::Custom
    ) noexcept {
        using Value = typename BindingT::Value;

        PropertyUiDesc resolved_ui = ui_desc;
        if (resolved_ui.control == PropertyUiControl::Default) {
            resolved_ui.control = PropertyValueTraits<Value>::default_control;
        }

        return boundProperty<BindingT>(
            id,
            PropertyValueTraits<Value>::value_kind,
            resolved_ui,
            edit_policy,
            binding_kind
        );
    }

    template<typename BindingT>
    [[nodiscard]] constexpr PropertySchema readonlyBoundField(
        std::string_view id,
        PropertyUiDesc   ui_desc
    ) noexcept {
        return boundField<BindingT>(id, ui_desc, PropertyEditPolicy::Readonly);
    }

    [[nodiscard]] constexpr PropertySchema derivedProperty(
        std::string_view     id,
        PropertyValueKind    value_kind,
        PropertyUiDesc       ui_desc,
        PropertyAccessorDesc accessor
    ) noexcept {
        return customProperty(
            id,
            value_kind,
            ui_desc,
            accessor,
            PropertyEditPolicy::ReadWrite,
            PropertyBindingKind::Derived
        );
    }

    [[nodiscard]] constexpr ActionSchema commandAction(
        std::string_view id,
        ActionUiDesc     ui_desc,
        std::string_view command_id
    ) noexcept {
        ActionSchema action{};
        action.id         = id;
        action.ui         = ui_desc;
        action.command_id = command_id;
        return action;
    }

    // 兼容旧 reflected schema 写法；新字段优先使用 reflectedField<ValueT>()。
    [[nodiscard]] constexpr PropertySchema reflectedBool(
        std::string_view id,
        std::string_view field_path,
        PropertyUiDesc   ui_desc
    ) noexcept {
        return reflectedField<bool>(id, field_path)
            .ui(ui_desc.group, ui_desc.label, ui_desc.order, ui_desc.control, ui_desc.tooltip)
            .build();
    }

    [[nodiscard]] constexpr PropertySchema reflectedString(
        std::string_view id,
        std::string_view field_path,
        PropertyUiDesc   ui_desc
    ) noexcept {
        return reflectedField<std::string>(id, field_path)
            .ui(ui_desc.group, ui_desc.label, ui_desc.order, ui_desc.control, ui_desc.tooltip)
            .build();
    }

    [[nodiscard]] constexpr PropertySchema reflectedFloat(
        std::string_view id,
        std::string_view field_path,
        PropertyUiDesc   ui_desc
    ) noexcept {
        return reflectedField<core::f32>(id, field_path)
            .ui(ui_desc.group, ui_desc.label, ui_desc.order, ui_desc.control, ui_desc.tooltip)
            .build();
    }

    [[nodiscard]] constexpr PropertySchema reflectedVec3(
        std::string_view id,
        std::string_view field_path,
        PropertyUiDesc   ui_desc
    ) noexcept {
        return reflectedField<Vec3Value>(id, field_path)
            .ui(ui_desc.group, ui_desc.label, ui_desc.order, ui_desc.control, ui_desc.tooltip)
            .build();
    }

    [[nodiscard]] constexpr PropertySchema reflectedColor3(
        std::string_view id,
        std::string_view field_path,
        PropertyUiDesc   ui_desc
    ) noexcept {
        return reflectedField<Color3Value>(id, field_path)
            .ui(ui_desc.group, ui_desc.label, ui_desc.order, ui_desc.control, ui_desc.tooltip)
            .build();
    }

    // 兼容旧 bound schema 写法；新字段优先使用 field<BindingT>()。
    template<typename BindingT>
    [[nodiscard]] constexpr PropertySchema boundFloat(
        std::string_view   id,
        PropertyUiDesc     ui_desc,
        PropertyEditPolicy edit_policy = PropertyEditPolicy::ReadWrite
    ) noexcept {
        return boundField<BindingT>(id, ui_desc, edit_policy);
    }

    template<typename BindingT>
    [[nodiscard]] constexpr PropertySchema boundVec3(
        std::string_view    id,
        PropertyUiDesc      ui_desc,
        PropertyEditPolicy  edit_policy  = PropertyEditPolicy::ReadWrite,
        PropertyBindingKind binding_kind = PropertyBindingKind::Custom
    ) noexcept {
        return boundField<BindingT>(id, ui_desc, edit_policy, binding_kind);
    }

    template<typename BindingT>
    [[nodiscard]] constexpr PropertySchema boundEnum(
        std::string_view   id,
        PropertyUiDesc     ui_desc,
        PropertyEditPolicy edit_policy = PropertyEditPolicy::ReadWrite
    ) noexcept {
        return boundProperty<BindingT>(id, PropertyValueKind::Enum, ui_desc, edit_policy);
    }

    template<typename BindingT>
    [[nodiscard]] constexpr PropertySchema readonlyBoundFloat(
        std::string_view id,
        PropertyUiDesc   ui_desc
    ) noexcept {
        return readonlyBoundField<BindingT>(id, ui_desc);
    }

    template<typename BindingT>
    [[nodiscard]] constexpr PropertySchema boundAssetRef(
        std::string_view   id,
        PropertyUiDesc     ui_desc,
        PropertyEditPolicy edit_policy = PropertyEditPolicy::ReadWrite
    ) noexcept {
        return boundField<BindingT>(id, ui_desc, edit_policy);
    }

    template<typename BindingT>
    [[nodiscard]] constexpr PropertySchema readonlyBoundText(
        std::string_view id,
        PropertyUiDesc   ui_desc
    ) noexcept {
        return boundProperty<BindingT>(id, PropertyValueKind::Text, ui_desc, PropertyEditPolicy::Readonly);
    }

    template<typename BindingT>
    [[nodiscard]] constexpr PropertySchema derivedBoundVec3(
        std::string_view id,
        PropertyUiDesc   ui_desc
    ) noexcept {
        return boundField<BindingT>(id, ui_desc, PropertyEditPolicy::ReadWrite, PropertyBindingKind::Derived);
    }

    [[nodiscard]] constexpr PropertySchema withEnumOptions(
        PropertySchema                  property,
        std::span<EnumOptionDesc const> options
    ) noexcept {
        property.enum_options = options;
        return property;
    }

    [[nodiscard]] constexpr PropertySchema withVisibleIf(
        PropertySchema                           property,
        std::span<VisibilityConditionDesc const> conditions
    ) noexcept {
        property.visible_if = conditions;
        return property;
    }

    [[nodiscard]] constexpr PropertySchema withAssetConstraint(
        PropertySchema      property,
        AssetConstraintDesc constraint
    ) noexcept {
        property.asset_constraint = constraint;
        return property;
    }

    [[nodiscard]] constexpr PropertySchema withNumericRange(
        PropertySchema   property,
        NumericRangeDesc range
    ) noexcept {
        property.numeric_range = range;
        return property;
    }

} // namespace delta::grfx::schema

#endif // DELTA_GRFX_SCHEMA_DEFINITION_PROPERTY_BUILDER_HPP
