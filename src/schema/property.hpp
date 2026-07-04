#ifndef DELTA_GRFX_SCHEMA_PROPERTY_HPP
#define DELTA_GRFX_SCHEMA_PROPERTY_HPP

#include <span>
#include <string_view>

#include "schema/value.hpp"

namespace delta::grfx::schema {

    struct SchemaOperationOutcome;

    struct ObjectRef {
        void *object = nullptr;
    };

    struct ConstObjectRef {
        void const *object = nullptr;
    };

    struct PropertyAccessContext {
        ConstObjectRef read_object;
        ObjectRef      write_object;
    };

    using PropertyReadFn  = SchemaOperationOutcome (*)(PropertyAccessContext const &context, PropertyValue &out_value);
    using PropertyWriteFn = SchemaOperationOutcome (*)(PropertyAccessContext &context, PropertyValue const &value);
    using PropertyResetFn = SchemaOperationOutcome (*)(PropertyAccessContext &context);

    enum class PropertyBindingKind {
        ReflectedPath,
        VariantPath,
        Derived,
        Custom,
    };

    enum class PropertyEditPolicy {
        ReadWrite,
        Readonly,
        Hidden,
    };

    enum class PropertyUiControl {
        Default,
        Checkbox,
        DragFloat,
        DragVec3,
        ColorPicker,
        TextBox,
        ComboBox,
        AssetPicker,
        TextValue,
    };

    struct EnumOptionDesc {
        std::string_view id;
        std::string_view label;
    };

    struct NumericRangeDesc {
        double min         = 0.0;
        double max         = 0.0;
        double step        = 0.01;
        bool   has_min     = false;
        bool   has_max     = false;
        bool   logarithmic = false;
    };

    struct AssetConstraintDesc {
        std::string_view asset_type;
        std::string_view uri_scheme;
    };

    struct VisibilityConditionDesc {
        std::string_view property_id;
        std::string_view equals;
    };

    struct PropertyUiDesc {
        std::string_view  group;
        std::string_view  label;
        std::string_view  tooltip;
        PropertyUiControl control = PropertyUiControl::Default;
        int               order   = 0;
    };

    struct PropertyAccessorDesc {
        PropertyReadFn  read  = nullptr;
        PropertyWriteFn write = nullptr;
        PropertyResetFn reset = nullptr;
    };

    struct PropertySchema {
        std::string_view id;

        PropertyValueKind   value_kind   = PropertyValueKind::Text;
        PropertyEditPolicy  edit_policy  = PropertyEditPolicy::ReadWrite;
        PropertyBindingKind binding_kind = PropertyBindingKind::ReflectedPath;

        std::string_view field_path;

        std::span<EnumOptionDesc const>          enum_options;
        NumericRangeDesc                         numeric_range;
        AssetConstraintDesc                      asset_constraint;
        std::span<VisibilityConditionDesc const> visible_if;
        PropertyUiDesc                           ui;
        PropertyAccessorDesc                     accessor;
    };

} // namespace delta::grfx::schema

#endif // DELTA_GRFX_SCHEMA_PROPERTY_HPP
