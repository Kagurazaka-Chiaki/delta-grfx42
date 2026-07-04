
#include "scene/schema.hpp"

#include <doctest/doctest.h>

#include <array>
#include <span>
#include <string>
#include <string_view>
#include <variant>

#include "schema/component.hpp"
#include "schema/definition/property_builder.hpp"
#include "schema/property_lens.hpp"
#include "schema/runtime/registry.hpp"

namespace delta::grfx::scene {

    namespace {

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

        TEST_CASE("schema property binding reads and writes through member lens") {
            BindingTestComponent               component{};
            schema::PropertyAccessorDesc const accessor = schema::lensAccessor<BindingTestValueBinding>();
            schema::PropertyAccessContext      context{
                .read_object  = schema::ConstObjectRef{.object = &component},
                .write_object = schema::ObjectRef{.object = &component},
            };

            schema::PropertyValue          value;
            schema::SchemaOperationOutcome read_result = accessor.read(context, value);
            CHECK(core::ok(read_result.status));
            CHECK(std::get<core::f32>(value) == doctest::Approx(1.0F));

            schema::PropertyValue const    after_value  = core::f32{2.5F};
            schema::SchemaOperationOutcome write_result = accessor.write(context, after_value);
            CHECK(core::ok(write_result.status));
            CHECK(write_result.changed);
            CHECK(component.value == doctest::Approx(2.5F));
        }

        TEST_CASE("schema property binding reports null object and type mismatch") {
            BindingTestComponent               component{};
            schema::PropertyAccessorDesc const accessor = schema::lensAccessor<BindingTestValueBinding>();

            schema::PropertyValue          value;
            schema::PropertyAccessContext  null_context{};
            schema::SchemaOperationOutcome read_result = accessor.read(null_context, value);
            CHECK(read_result.status.error().code == schema::AccessErrorCode::InvalidObject);

            schema::PropertyAccessContext context{
                .read_object  = schema::ConstObjectRef{.object = &component},
                .write_object = schema::ObjectRef{.object = &component},
            };
            schema::SchemaOperationOutcome write_result =
                accessor.write(context, schema::PropertyValue{std::string{"not a float"}});
            CHECK(write_result.status.error().code == schema::AccessErrorCode::TypeMismatch);
        }

        TEST_CASE("schema property binding reads and writes vec3 values") {
            BindingVec3Component               component{};
            schema::PropertyAccessorDesc const accessor = schema::lensAccessor<BindingTestVec3Binding>();
            schema::PropertyAccessContext      context{
                .read_object  = schema::ConstObjectRef{.object = &component},
                .write_object = schema::ObjectRef{.object = &component},
            };

            schema::PropertyValue          value;
            schema::SchemaOperationOutcome read_result = accessor.read(context, value);
            CHECK(core::ok(read_result.status));
            schema::Vec3Value const *read_value = std::get_if<schema::Vec3Value>(&value);
            CHECK(read_value != nullptr);
            if (read_value == nullptr) {
                return;
            }
            CHECK(read_value->x == doctest::Approx(1.0F));
            CHECK(read_value->y == doctest::Approx(2.0F));
            CHECK(read_value->z == doctest::Approx(3.0F));

            schema::Vec3Value const        after_value{4.0F, 5.0F, 6.0F};
            schema::SchemaOperationOutcome write_result =
                accessor.write(context, schema::PropertyValue{after_value});
            CHECK(core::ok(write_result.status));
            CHECK(write_result.changed);
            CHECK(component.value == after_value);
        }

        TEST_CASE("schema property binding reads and writes asset ref values") {
            BindingAssetComponent              component{};
            schema::PropertyAccessorDesc const accessor = schema::lensAccessor<BindingTestAssetBinding>();
            schema::PropertyAccessContext      context{
                .read_object  = schema::ConstObjectRef{.object = &component},
                .write_object = schema::ObjectRef{.object = &component},
            };

            schema::PropertyValue          value;
            schema::SchemaOperationOutcome read_result = accessor.read(context, value);
            CHECK(core::ok(read_result.status));
            schema::AssetRefValue const *read_value = std::get_if<schema::AssetRefValue>(&value);
            CHECK(read_value != nullptr);
            if (read_value == nullptr) {
                return;
            }
            CHECK(read_value->uri == "asset://old");
            CHECK(read_value->id == 7U);

            schema::AssetRefValue const    after_value{"asset://new", 42U};
            schema::SchemaOperationOutcome write_result =
                accessor.write(context, schema::PropertyValue{after_value});
            CHECK(core::ok(write_result.status));
            CHECK(write_result.changed);
            CHECK(component.value == after_value);
        }

        TEST_CASE("schema registry rejects readonly bound property writes") {
            static constexpr std::array<schema::PropertySchema, 1> kProperties{
                schema::readonlyBoundFloat<ReadonlyBindingTestValueBinding>(
                    "test.readonly",
                    schema::ui("Test", "Readonly", schema::PropertyUiControl::TextValue, 0)
                ),
            };
            static constexpr std::array<schema::ActionSchema, 0> kActions{};

            schema::SchemaRegistry     registry;
            schema::AccessStatus const register_status = registry.registerComponent(schema::ComponentSchema{
                .id         = "test.component",
                .label      = "Test Component",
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
            schema::SchemaOperationOutcome const write_result =
                registry.writeProperty("test.component", "test.readonly", context, schema::PropertyValue{core::f32{4.0F}});
            CHECK(write_result.status.error().code == schema::AccessErrorCode::Readonly);
        }

        TEST_CASE("schema registry rejects readonly bound text writes") {
            static constexpr std::array<schema::PropertySchema, 1> kProperties{
                schema::readonlyBoundText<ReadonlyTextBindingTestValueBinding>(
                    "test.readonly_text",
                    schema::ui("Test", "Readonly Text", schema::PropertyUiControl::TextValue, 0)
                ),
            };
            static constexpr std::array<schema::ActionSchema, 0> kActions{};

            schema::SchemaRegistry     registry;
            schema::AccessStatus const register_status = registry.registerComponent(schema::ComponentSchema{
                .id         = "test.text_component",
                .label      = "Test Text Component",
                .type_info  = {},
                .properties = std::span{kProperties},
                .actions    = std::span{kActions},
            });
            CHECK(core::ok(register_status));

            BindingTextComponent          component{};
            schema::PropertyAccessContext context{
                .read_object  = schema::ConstObjectRef{.object = &component},
                .write_object = schema::ObjectRef{.object = &component},
            };
            schema::SchemaOperationOutcome const write_result = registry.writeProperty(
                "test.text_component",
                "test.readonly_text",
                context,
                schema::PropertyValue{std::string{"changed"}}
            );
            CHECK(write_result.status.error().code == schema::AccessErrorCode::Readonly);
        }

    } // namespace

} // namespace delta::grfx::scene
