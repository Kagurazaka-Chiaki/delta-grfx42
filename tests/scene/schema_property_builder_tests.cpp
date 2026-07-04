
#include "scene/schema.hpp"

#include <doctest/doctest.h>

#include <array>
#include <span>
#include <string>
#include <string_view>

#include "schema/component.hpp"
#include "schema/definition/property_builder.hpp"
#include "schema/property_lens.hpp"
#include "schema/runtime/registry.hpp"
#include "schema_test_helpers.hpp"

namespace delta::grfx::scene {

    namespace {

        using test::findComponentProperty;

        struct BindingTestComponent {
            core::f32 value = 1.0F;
        };

        struct BindingVec3Component {
            schema::Vec3Value value{1.0F, 2.0F, 3.0F};
        };

        struct BindingAssetComponent {
            schema::AssetRefValue value{"asset://old", 7U};
        };

        struct BindingTextComponent {
            std::string value = "readonly";
        };

        struct BindingTestLens {
            using Value                     = core::f32;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(core::f32 const &value) {
                return schema::propertyLensReadOk(value);
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(core::f32 &target, Value const &value) {
                bool const changed = target != value;
                target             = value;
                return schema::operationOk(changed);
            }
        };

        struct BindingVec3Lens {
            using Value                     = schema::Vec3Value;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(schema::Vec3Value const &value) {
                return schema::propertyLensReadOk(value);
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(schema::Vec3Value &target, Value const &value) {
                bool const changed = target != value;
                target             = value;
                return schema::operationOk(changed);
            }
        };

        struct BindingAssetLens {
            using Value                     = schema::AssetRefValue;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(schema::AssetRefValue const &value) {
                return schema::propertyLensReadOk(value);
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(schema::AssetRefValue &target, Value const &value) {
                bool const changed = target != value;
                target             = value;
                return schema::operationOk(changed);
            }
        };

        struct ReadonlyBindingTestLens {
            using Value                     = core::f32;
            static constexpr bool kWritable = false;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(core::f32 const &value) {
                return schema::propertyLensReadOk(value);
            }
        };

        struct ReadonlyTextBindingTestLens {
            using Value                     = std::string;
            static constexpr bool kWritable = false;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(std::string const &value) {
                return schema::propertyLensReadOk(value);
            }
        };

        using BindingTestValueBinding =
            schema::MemberPropertyLensBinding<BindingTestComponent, &BindingTestComponent::value, BindingTestLens>;
        using BindingTestVec3Binding =
            schema::MemberPropertyLensBinding<BindingVec3Component, &BindingVec3Component::value, BindingVec3Lens>;
        using BindingTestAssetBinding =
            schema::MemberPropertyLensBinding<BindingAssetComponent, &BindingAssetComponent::value, BindingAssetLens>;
        using ReadonlyBindingTestValueBinding =
            schema::MemberPropertyLensBinding<BindingTestComponent, &BindingTestComponent::value, ReadonlyBindingTestLens>;
        using ReadonlyTextBindingTestValueBinding =
            schema::MemberPropertyLensBinding<BindingTextComponent, &BindingTextComponent::value, ReadonlyTextBindingTestLens>;

        TEST_CASE("schema boundField generates typed float property schema") {
            schema::PropertySchema const property = schema::boundField<BindingTestValueBinding>(
                "test.bound_float",
                schema::ui("Test", "Float", schema::PropertyUiControl::Default, 0)
            );
            CHECK(property.value_kind == schema::PropertyValueKind::Float);
            CHECK(property.ui.control == schema::PropertyUiControl::DragFloat);
            CHECK(property.accessor.read != nullptr);
            CHECK(property.accessor.write != nullptr);

            BindingTestComponent          component{};
            schema::PropertyAccessContext context{
                .read_object  = schema::ConstObjectRef{.object = &component},
                .write_object = schema::ObjectRef{.object = &component},
            };
            schema::SchemaOperationOutcome const write_result =
                property.accessor.write(context, schema::PropertyValue{core::f32{7.0F}});
            CHECK(core::ok(write_result.status));
            CHECK(component.value == doctest::Approx(7.0F));
        }

        TEST_CASE("schema boundField generates typed vec3 property schema") {
            schema::PropertySchema const property = schema::boundField<BindingTestVec3Binding>(
                "test.bound_vec3",
                schema::ui("Test", "Vector", schema::PropertyUiControl::Default, 0)
            );
            CHECK(property.value_kind == schema::PropertyValueKind::Vec3);
            CHECK(property.ui.control == schema::PropertyUiControl::DragVec3);
            CHECK(property.accessor.read != nullptr);
            CHECK(property.accessor.write != nullptr);
        }

        TEST_CASE("schema boundField generates typed asset ref property schema") {
            schema::PropertySchema const property = schema::boundField<BindingTestAssetBinding>(
                "test.bound_asset",
                schema::ui("Test", "Asset", schema::PropertyUiControl::Default, 0)
            );
            CHECK(property.value_kind == schema::PropertyValueKind::AssetRef);
            CHECK(property.ui.control == schema::PropertyUiControl::AssetPicker);
            CHECK(property.accessor.read != nullptr);
            CHECK(property.accessor.write != nullptr);
        }

        TEST_CASE("schema field builder generates typed float property schema") {
            schema::PropertySchema const property = schema::field<BindingTestValueBinding>("test.field_float")
                                                        .ui("Test", "Float", 3)
                                                        .build();
            CHECK(property.id == "test.field_float");
            CHECK(property.value_kind == schema::PropertyValueKind::Float);
            CHECK(property.binding_kind == schema::PropertyBindingKind::Custom);
            CHECK(property.edit_policy == schema::PropertyEditPolicy::ReadWrite);
            CHECK(property.ui.group == "Test");
            CHECK(property.ui.label == "Float");
            CHECK(property.ui.order == 3);
            CHECK(property.ui.control == schema::PropertyUiControl::DragFloat);
            CHECK(property.accessor.read != nullptr);
            CHECK(property.accessor.write != nullptr);

            BindingTestComponent          component{};
            schema::PropertyAccessContext context{
                .read_object  = schema::ConstObjectRef{.object = &component},
                .write_object = schema::ObjectRef{.object = &component},
            };
            schema::SchemaOperationOutcome const write_result =
                property.accessor.write(context, schema::PropertyValue{core::f32{8.0F}});
            CHECK(core::ok(write_result.status));
            CHECK(component.value == doctest::Approx(8.0F));
        }

        TEST_CASE("schema field builder respects explicit ui control") {
            schema::PropertySchema const property = schema::field<BindingTestValueBinding>("test.field_control")
                                                        .ui("Test", "Readout", 4, schema::PropertyUiControl::TextValue)
                                                        .build();
            CHECK(property.value_kind == schema::PropertyValueKind::Float);
            CHECK(property.ui.control == schema::PropertyUiControl::TextValue);
        }

        TEST_CASE("schema readonlyBoundText generates readonly text property schema") {
            schema::PropertySchema const property = schema::readonlyBoundText<ReadonlyTextBindingTestValueBinding>(
                "test.readonly_text",
                schema::ui("Test", "Readonly Text", schema::PropertyUiControl::TextValue, 0)
            );
            CHECK(property.value_kind == schema::PropertyValueKind::Text);
            CHECK(property.edit_policy == schema::PropertyEditPolicy::Readonly);
            CHECK(property.accessor.read != nullptr);
            CHECK(property.accessor.write == nullptr);
        }

        TEST_CASE("schema field builder writes policy and facet metadata") {
            static constexpr std::array<schema::EnumOptionDesc, 2> kOptions{
                schema::EnumOptionDesc{.id = "A", .label = "A"},
                schema::EnumOptionDesc{.id = "B", .label = "B"},
            };
            static constexpr std::array<schema::VisibilityConditionDesc, 1> kVisibility{
                schema::VisibilityConditionDesc{.property_id = "test.mode", .equals = "A"},
            };
            constexpr schema::NumericRangeDesc kRange{
                .min         = 0.0,
                .max         = 10.0,
                .step        = 0.5,
                .has_min     = true,
                .has_max     = true,
                .logarithmic = false,
            };
            constexpr schema::AssetConstraintDesc kAssetConstraint{
                .asset_type = "Texture",
                .uri_scheme = "content",
            };

            schema::PropertySchema const property = schema::field<BindingTestAssetBinding>("test.field_asset")
                                                        .ui("Test", "Asset", 5)
                                                        .readonly()
                                                        .derived()
                                                        .asset(kAssetConstraint)
                                                        .enumOptions(std::span{kOptions})
                                                        .visibleIf(std::span{kVisibility})
                                                        .numericRange(kRange)
                                                        .build();

            CHECK(property.value_kind == schema::PropertyValueKind::AssetRef);
            CHECK(property.edit_policy == schema::PropertyEditPolicy::Readonly);
            CHECK(property.binding_kind == schema::PropertyBindingKind::Derived);
            CHECK(property.asset_constraint.asset_type == "Texture");
            CHECK(property.asset_constraint.uri_scheme == "content");
            CHECK(property.enum_options.data() == kOptions.data());
            CHECK(property.enum_options.size() == kOptions.size());
            CHECK(property.visible_if.data() == kVisibility.data());
            CHECK(property.visible_if.size() == kVisibility.size());
            CHECK(property.numeric_range.min == doctest::Approx(0.0));
            CHECK(property.numeric_range.max == doctest::Approx(10.0));
            CHECK(property.numeric_range.step == doctest::Approx(0.5));
            CHECK(property.numeric_range.has_min);
            CHECK(property.numeric_range.has_max);
            CHECK_FALSE(property.numeric_range.logarithmic);
        }

        TEST_CASE("schema field builder readonly policy is enforced by registry") {
            static constexpr std::array<schema::PropertySchema, 1> kProperties{
                schema::field<ReadonlyBindingTestValueBinding>("test.field_readonly")
                    .ui("Test", "Readonly", 0)
                    .readonly()
                    .build(),
            };
            static constexpr std::array<schema::ActionSchema, 0> kActions{};

            schema::SchemaRegistry     registry;
            schema::AccessStatus const register_status = registry.registerComponent(schema::ComponentSchema{
                .id         = "test.field_readonly_component",
                .label      = "Field Readonly Component",
                .type_info  = {},
                .properties = std::span{kProperties},
                .actions    = std::span{kActions},
            });
            CHECK(core::ok(register_status));

            BindingTestComponent          component{};
            schema::PropertyAccessContext context{
                .read_object  = schema::ConstObjectRef{.object = &component},
                .write_object = schema::ObjectRef{.object = &component},
            };
            schema::SchemaOperationOutcome const write_result = registry.writeProperty(
                "test.field_readonly_component",
                "test.field_readonly",
                context,
                schema::PropertyValue{core::f32{4.0F}}
            );
            CHECK(write_result.status.error().code == schema::AccessErrorCode::Readonly);
        }

        TEST_CASE("schema reflectedField generates typed reflected property schema") {
            schema::PropertySchema const bool_property =
                schema::reflectedField<bool>("test.reflected_bool", "enabled").ui("Test", "Enabled", 0).build();
            CHECK(bool_property.id == "test.reflected_bool");
            CHECK(bool_property.value_kind == schema::PropertyValueKind::Bool);
            CHECK(bool_property.binding_kind == schema::PropertyBindingKind::ReflectedPath);
            CHECK(bool_property.field_path == "enabled");
            CHECK(bool_property.ui.control == schema::PropertyUiControl::Checkbox);
            CHECK(bool_property.accessor.read == nullptr);
            CHECK(bool_property.accessor.write == nullptr);

            schema::PropertySchema const float_property =
                schema::reflectedField<core::f32>("test.reflected_float", "intensity")
                    .ui("Test", "Intensity", 1)
                    .build();
            CHECK(float_property.value_kind == schema::PropertyValueKind::Float);
            CHECK(float_property.ui.control == schema::PropertyUiControl::DragFloat);

            schema::PropertySchema const color_property =
                schema::reflectedField<schema::Color3Value>("test.reflected_color", "color")
                    .ui("Test", "Color", 2)
                    .build();
            CHECK(color_property.value_kind == schema::PropertyValueKind::Color3);
            CHECK(color_property.ui.control == schema::PropertyUiControl::ColorPicker);
        }

        TEST_CASE("schema reflectedField supports ui override and metadata") {
            static constexpr std::array<schema::VisibilityConditionDesc, 1> kVisibility{
                schema::VisibilityConditionDesc{.property_id = "test.visible", .equals = "true"},
            };
            constexpr schema::NumericRangeDesc kRange{
                .min         = 0.0,
                .max         = 1.0,
                .step        = 0.1,
                .has_min     = true,
                .has_max     = true,
                .logarithmic = false,
            };

            schema::PropertySchema const property =
                schema::reflectedField<core::f32>("test.reflected_metadata", "value")
                    .ui("Test", "Readout", 7, schema::PropertyUiControl::TextValue)
                    .readonly()
                    .visibleIf(std::span{kVisibility})
                    .numericRange(kRange)
                    .build();

            CHECK(property.value_kind == schema::PropertyValueKind::Float);
            CHECK(property.binding_kind == schema::PropertyBindingKind::ReflectedPath);
            CHECK(property.field_path == "value");
            CHECK(property.edit_policy == schema::PropertyEditPolicy::Readonly);
            CHECK(property.ui.control == schema::PropertyUiControl::TextValue);
            CHECK(property.visible_if.data() == kVisibility.data());
            CHECK(property.visible_if.size() == kVisibility.size());
            CHECK(property.numeric_range.min == doctest::Approx(0.0));
            CHECK(property.numeric_range.max == doctest::Approx(1.0));
            CHECK(property.numeric_range.step == doctest::Approx(0.1));
            CHECK(property.numeric_range.has_min);
            CHECK(property.numeric_range.has_max);
        }

        TEST_CASE("legacy reflected helpers keep reflectedField semantics") {
            schema::PropertySchema const bool_property = schema::reflectedBool(
                "test.legacy_bool",
                "enabled",
                schema::ui("Test", "Enabled", schema::PropertyUiControl::Checkbox, 0)
            );
            CHECK(bool_property.value_kind == schema::PropertyValueKind::Bool);
            CHECK(bool_property.binding_kind == schema::PropertyBindingKind::ReflectedPath);
            CHECK(bool_property.field_path == "enabled");
            CHECK(bool_property.ui.control == schema::PropertyUiControl::Checkbox);

            schema::PropertySchema const float_property = schema::reflectedFloat(
                "test.legacy_float",
                "intensity",
                schema::ui("Test", "Intensity", schema::PropertyUiControl::DragFloat, 1)
            );
            CHECK(float_property.value_kind == schema::PropertyValueKind::Float);
            CHECK(float_property.binding_kind == schema::PropertyBindingKind::ReflectedPath);
            CHECK(float_property.field_path == "intensity");

            schema::PropertySchema const color_property = schema::reflectedColor3(
                "test.legacy_color",
                "color",
                schema::ui("Test", "Color", schema::PropertyUiControl::ColorPicker, 2)
            );
            CHECK(color_property.value_kind == schema::PropertyValueKind::Color3);
            CHECK(color_property.binding_kind == schema::PropertyBindingKind::ReflectedPath);
            CHECK(color_property.field_path == "color");
        }

        TEST_CASE("migrated component schemas keep field builder property semantics") {
            schema::PropertySchema const *rotation =
                findComponentProperty(SceneComponentKind::Transform, "scene.transform.rotation_vector");
            CHECK(rotation != nullptr);
            if (rotation != nullptr) {
                CHECK(rotation->value_kind == schema::PropertyValueKind::Vec3);
                CHECK(rotation->binding_kind == schema::PropertyBindingKind::Derived);
                CHECK(rotation->edit_policy == schema::PropertyEditPolicy::ReadWrite);
                CHECK(rotation->ui.control == schema::PropertyUiControl::DragVec3);
            }

            schema::PropertySchema const *mesh =
                findComponentProperty("scene.static_mesh", "scene.static_mesh.mesh");
            CHECK(mesh != nullptr);
            if (mesh != nullptr) {
                CHECK(mesh->value_kind == schema::PropertyValueKind::AssetRef);
                CHECK(mesh->binding_kind == schema::PropertyBindingKind::Custom);
                CHECK(mesh->asset_constraint.asset_type == "StaticMesh");
                CHECK(mesh->ui.control == schema::PropertyUiControl::AssetPicker);
            }

            schema::PropertySchema const *skybox_right =
                findComponentProperty("scene.skybox", "scene.skybox.right");
            CHECK(skybox_right != nullptr);
            if (skybox_right != nullptr) {
                CHECK(skybox_right->value_kind == schema::PropertyValueKind::AssetRef);
                CHECK(skybox_right->binding_kind == schema::PropertyBindingKind::Custom);
                CHECK(skybox_right->asset_constraint.asset_type == "Texture");
                CHECK(skybox_right->ui.control == schema::PropertyUiControl::AssetPicker);
            }

            schema::PropertySchema const *skybox_enabled =
                findComponentProperty("scene.skybox", "scene.skybox.enabled");
            CHECK(skybox_enabled != nullptr);
            if (skybox_enabled != nullptr) {
                CHECK(skybox_enabled->value_kind == schema::PropertyValueKind::Bool);
                CHECK(skybox_enabled->binding_kind == schema::PropertyBindingKind::ReflectedPath);
                CHECK(skybox_enabled->field_path == "enabled");
                CHECK(skybox_enabled->edit_policy == schema::PropertyEditPolicy::ReadWrite);
                CHECK(skybox_enabled->ui.control == schema::PropertyUiControl::Checkbox);
            }

            schema::PropertySchema const *skybox_color =
                findComponentProperty("scene.skybox", "scene.skybox.sky_color");
            CHECK(skybox_color != nullptr);
            if (skybox_color != nullptr) {
                CHECK(skybox_color->value_kind == schema::PropertyValueKind::Color3);
                CHECK(skybox_color->binding_kind == schema::PropertyBindingKind::ReflectedPath);
                CHECK(skybox_color->field_path == "sky_color");
                CHECK(skybox_color->ui.control == schema::PropertyUiControl::ColorPicker);
            }

            schema::PropertySchema const *directional_light_intensity =
                findComponentProperty("scene.directional_light", "scene.directional_light.intensity");
            CHECK(directional_light_intensity != nullptr);
            if (directional_light_intensity != nullptr) {
                CHECK(directional_light_intensity->value_kind == schema::PropertyValueKind::Float);
                CHECK(directional_light_intensity->binding_kind == schema::PropertyBindingKind::ReflectedPath);
                CHECK(directional_light_intensity->field_path == "intensity");
                CHECK(directional_light_intensity->edit_policy == schema::PropertyEditPolicy::ReadWrite);
                CHECK(directional_light_intensity->ui.control == schema::PropertyUiControl::DragFloat);
            }
        }

        TEST_CASE("schema readonlyBoundField generates readonly property schema") {
            static constexpr std::array<schema::PropertySchema, 1> kProperties{
                schema::readonlyBoundField<ReadonlyBindingTestValueBinding>(
                    "test.readonly_field",
                    schema::ui("Test", "Readonly Field", schema::PropertyUiControl::Default, 0)
                ),
            };
            static constexpr std::array<schema::ActionSchema, 0> kActions{};

            CHECK(kProperties.front().value_kind == schema::PropertyValueKind::Float);
            CHECK(kProperties.front().ui.control == schema::PropertyUiControl::DragFloat);

            schema::SchemaRegistry     registry;
            schema::AccessStatus const register_status = registry.registerComponent(schema::ComponentSchema{
                .id         = "test.readonly_field_component",
                .label      = "Readonly Field Component",
                .type_info  = {},
                .properties = std::span{kProperties},
                .actions    = std::span{kActions},
            });
            CHECK(core::ok(register_status));

            BindingTestComponent          component{};
            schema::PropertyAccessContext context{
                .read_object  = schema::ConstObjectRef{.object = &component},
                .write_object = schema::ObjectRef{.object = &component},
            };
            schema::SchemaOperationOutcome const write_result = registry.writeProperty(
                "test.readonly_field_component",
                "test.readonly_field",
                context,
                schema::PropertyValue{core::f32{4.0F}}
            );
            CHECK(write_result.status.error().code == schema::AccessErrorCode::Readonly);
        }

        TEST_CASE("schema legacy boundEnum keeps explicit enum kind") {
            schema::PropertySchema const property = schema::boundEnum<BindingTestValueBinding>(
                "test.bound_enum",
                schema::ui("Test", "Enum", schema::PropertyUiControl::ComboBox, 0)
            );
            CHECK(property.value_kind == schema::PropertyValueKind::Enum);
            CHECK(property.binding_kind == schema::PropertyBindingKind::Custom);
            CHECK(property.ui.control == schema::PropertyUiControl::ComboBox);
            CHECK(property.accessor.read != nullptr);
        }

    } // namespace

} // namespace delta::grfx::scene
