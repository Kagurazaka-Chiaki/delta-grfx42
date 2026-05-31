#ifndef DELTA_GRFX_SCHEMA_PROPERTY_VALUE_TRAITS_HPP
#define DELTA_GRFX_SCHEMA_PROPERTY_VALUE_TRAITS_HPP

#include "core/types.hpp"

#include <string>
#include <utility>
#include <variant>

#include "schema/property.hpp"
#include "schema/value.hpp"

namespace delta::grfx::schema {

    template<typename ValueT>
    [[nodiscard]] ValueT const *propertyValueAs(PropertyValue const &value) noexcept {
        return std::get_if<ValueT>(&value);
    }

    template<typename ValueT>
    struct PropertyValueTraits;

    template<>
    struct PropertyValueTraits<bool> {
        static constexpr PropertyValueKind value_kind      = PropertyValueKind::Bool;
        static constexpr PropertyUiControl default_control = PropertyUiControl::Checkbox;

        [[nodiscard]] static PropertyValue encode(bool value) {
            return value;
        }

        [[nodiscard]] static bool const *decode(PropertyValue const &value) noexcept {
            return propertyValueAs<bool>(value);
        }
    };

    template<>
    struct PropertyValueTraits<core::i64> {
        static constexpr PropertyValueKind value_kind      = PropertyValueKind::Int;
        static constexpr PropertyUiControl default_control = PropertyUiControl::Default;

        [[nodiscard]] static PropertyValue encode(core::i64 value) {
            return value;
        }

        [[nodiscard]] static core::i64 const *decode(PropertyValue const &value) noexcept {
            return propertyValueAs<core::i64>(value);
        }
    };

    template<>
    struct PropertyValueTraits<core::f32> {
        static constexpr PropertyValueKind value_kind      = PropertyValueKind::Float;
        static constexpr PropertyUiControl default_control = PropertyUiControl::DragFloat;

        [[nodiscard]] static PropertyValue encode(core::f32 value) {
            return value;
        }

        [[nodiscard]] static core::f32 const *decode(PropertyValue const &value) noexcept {
            return propertyValueAs<core::f32>(value);
        }
    };

    template<>
    struct PropertyValueTraits<std::string> {
        static constexpr PropertyValueKind value_kind      = PropertyValueKind::String;
        static constexpr PropertyUiControl default_control = PropertyUiControl::TextBox;

        [[nodiscard]] static PropertyValue encode(std::string value) {
            return std::move(value);
        }

        [[nodiscard]] static std::string const *decode(PropertyValue const &value) noexcept {
            return propertyValueAs<std::string>(value);
        }
    };

    template<>
    struct PropertyValueTraits<Vec3Value> {
        static constexpr PropertyValueKind value_kind      = PropertyValueKind::Vec3;
        static constexpr PropertyUiControl default_control = PropertyUiControl::DragVec3;

        [[nodiscard]] static PropertyValue encode(Vec3Value value) {
            return value;
        }

        [[nodiscard]] static Vec3Value const *decode(PropertyValue const &value) noexcept {
            return propertyValueAs<Vec3Value>(value);
        }
    };

    template<>
    struct PropertyValueTraits<Color3Value> {
        static constexpr PropertyValueKind value_kind      = PropertyValueKind::Color3;
        static constexpr PropertyUiControl default_control = PropertyUiControl::ColorPicker;

        [[nodiscard]] static PropertyValue encode(Color3Value value) {
            return value;
        }

        [[nodiscard]] static Color3Value const *decode(PropertyValue const &value) noexcept {
            return propertyValueAs<Color3Value>(value);
        }
    };

    template<>
    struct PropertyValueTraits<EnumValue> {
        static constexpr PropertyValueKind value_kind      = PropertyValueKind::Enum;
        static constexpr PropertyUiControl default_control = PropertyUiControl::ComboBox;

        [[nodiscard]] static PropertyValue encode(EnumValue value) {
            return std::move(value);
        }

        [[nodiscard]] static EnumValue const *decode(PropertyValue const &value) noexcept {
            return propertyValueAs<EnumValue>(value);
        }
    };

    template<>
    struct PropertyValueTraits<AssetRefValue> {
        static constexpr PropertyValueKind value_kind      = PropertyValueKind::AssetRef;
        static constexpr PropertyUiControl default_control = PropertyUiControl::AssetPicker;

        [[nodiscard]] static PropertyValue encode(AssetRefValue value) {
            return std::move(value);
        }

        [[nodiscard]] static AssetRefValue const *decode(PropertyValue const &value) noexcept {
            return propertyValueAs<AssetRefValue>(value);
        }
    };

} // namespace delta::grfx::schema

#endif // DELTA_GRFX_SCHEMA_PROPERTY_VALUE_TRAITS_HPP
