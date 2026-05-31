
#include <doctest/doctest.h>

#include <string>

#include "schema/property_value_traits.hpp"

namespace delta::grfx::scene {

    namespace {

        TEST_CASE("schema property value traits expose value kinds and default controls") {
            CHECK(schema::PropertyValueTraits<bool>::value_kind == schema::PropertyValueKind::Bool);
            CHECK(schema::PropertyValueTraits<bool>::default_control == schema::PropertyUiControl::Checkbox);
            CHECK(schema::PropertyValueTraits<core::i64>::value_kind == schema::PropertyValueKind::Int);
            CHECK(schema::PropertyValueTraits<core::i64>::default_control == schema::PropertyUiControl::Default);
            CHECK(schema::PropertyValueTraits<core::f32>::value_kind == schema::PropertyValueKind::Float);
            CHECK(schema::PropertyValueTraits<core::f32>::default_control == schema::PropertyUiControl::DragFloat);
            CHECK(schema::PropertyValueTraits<std::string>::value_kind == schema::PropertyValueKind::String);
            CHECK(schema::PropertyValueTraits<std::string>::default_control == schema::PropertyUiControl::TextBox);
            CHECK(schema::PropertyValueTraits<schema::Vec3Value>::value_kind == schema::PropertyValueKind::Vec3);
            CHECK(schema::PropertyValueTraits<schema::Vec3Value>::default_control == schema::PropertyUiControl::DragVec3);
            CHECK(schema::PropertyValueTraits<schema::Color3Value>::value_kind == schema::PropertyValueKind::Color3);
            CHECK(
                schema::PropertyValueTraits<schema::Color3Value>::default_control ==
                schema::PropertyUiControl::ColorPicker
            );
            CHECK(schema::PropertyValueTraits<schema::EnumValue>::value_kind == schema::PropertyValueKind::Enum);
            CHECK(schema::PropertyValueTraits<schema::EnumValue>::default_control == schema::PropertyUiControl::ComboBox);
            CHECK(schema::PropertyValueTraits<schema::AssetRefValue>::value_kind == schema::PropertyValueKind::AssetRef);
            CHECK(
                schema::PropertyValueTraits<schema::AssetRefValue>::default_control ==
                schema::PropertyUiControl::AssetPicker
            );
        }

        TEST_CASE("schema property value traits encode and decode property values") {
            schema::PropertyValue const bool_value = schema::PropertyValueTraits<bool>::encode(true);
            bool const                 *bool_read  = schema::PropertyValueTraits<bool>::decode(bool_value);
            CHECK(bool_read != nullptr);
            if (bool_read != nullptr) {
                CHECK(*bool_read);
            }

            schema::PropertyValue const int_value = schema::PropertyValueTraits<core::i64>::encode(42);
            core::i64 const            *int_read  = schema::PropertyValueTraits<core::i64>::decode(int_value);
            CHECK(int_read != nullptr);
            if (int_read != nullptr) {
                CHECK(*int_read == 42);
            }

            schema::PropertyValue const float_value = schema::PropertyValueTraits<core::f32>::encode(1.25F);
            core::f32 const            *float_read  = schema::PropertyValueTraits<core::f32>::decode(float_value);
            CHECK(float_read != nullptr);
            if (float_read != nullptr) {
                CHECK(*float_read == doctest::Approx(1.25F));
            }

            schema::PropertyValue const string_value =
                schema::PropertyValueTraits<std::string>::encode(std::string{"hello"});
            std::string const *string_read = schema::PropertyValueTraits<std::string>::decode(string_value);
            CHECK(string_read != nullptr);
            if (string_read != nullptr) {
                CHECK(*string_read == "hello");
            }

            schema::Vec3Value const     vec3{1.0F, 2.0F, 3.0F};
            schema::PropertyValue const vec3_value = schema::PropertyValueTraits<schema::Vec3Value>::encode(vec3);
            schema::Vec3Value const    *vec3_read  = schema::PropertyValueTraits<schema::Vec3Value>::decode(vec3_value);
            CHECK(vec3_read != nullptr);
            if (vec3_read != nullptr) {
                CHECK(*vec3_read == vec3);
            }

            schema::Color3Value const   color{0.25F, 0.5F, 0.75F};
            schema::PropertyValue const color_value = schema::PropertyValueTraits<schema::Color3Value>::encode(color);
            schema::Color3Value const  *color_read =
                schema::PropertyValueTraits<schema::Color3Value>::decode(color_value);
            CHECK(color_read != nullptr);
            if (color_read != nullptr) {
                CHECK(*color_read == color);
            }

            schema::EnumValue const     enum_value_source{"Choice"};
            schema::PropertyValue const enum_value =
                schema::PropertyValueTraits<schema::EnumValue>::encode(enum_value_source);
            schema::EnumValue const *enum_read = schema::PropertyValueTraits<schema::EnumValue>::decode(enum_value);
            CHECK(enum_read != nullptr);
            if (enum_read != nullptr) {
                CHECK(*enum_read == enum_value_source);
            }

            schema::AssetRefValue const asset{"asset://texture", 99U};
            schema::PropertyValue const asset_value =
                schema::PropertyValueTraits<schema::AssetRefValue>::encode(asset);
            schema::AssetRefValue const *asset_read =
                schema::PropertyValueTraits<schema::AssetRefValue>::decode(asset_value);
            CHECK(asset_read != nullptr);
            if (asset_read != nullptr) {
                CHECK(*asset_read == asset);
            }
        }

    } // namespace

} // namespace delta::grfx::scene
