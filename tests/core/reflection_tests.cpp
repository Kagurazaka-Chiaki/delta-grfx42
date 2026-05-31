#include "core/reflection.hpp"
#include "core/type_id.hpp"
#include "core/types.hpp"
#include "math/reflection.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <ostream>
#include <string_view>

namespace test_types {

    struct Vec2 {
        delta::grfx::core::f32 x = 0.0F;
        delta::grfx::core::f32 y = 0.0F;
    };

} // namespace test_types

template<>
struct delta::grfx::core::TypeTraits<test_types::Vec2> {
    static constexpr std::string_view kName = "test.Vec2";

    static inline auto const kFields = fieldList(
        memberField<&test_types::Vec2::x>("x"),
        memberField<&test_types::Vec2::y>("y")
    );
};

namespace {

    void checkFieldsAreValid(delta::grfx::core::TypeInfo const &info) {
        for (std::size_t index = 0; index < info.fields.size(); ++index) {
            delta::grfx::core::FieldInfo const &field = info.fields[index];
            CHECK_FALSE(field.name.empty());
            CHECK(field.type_id.isValid());
            CHECK(field.size > 0);
            CHECK(field.alignment > 0);
            CHECK(field.const_address != nullptr);
            CHECK(field.mutable_address != nullptr);
            if (field.has_stable_offset) {
                CHECK(field.offset + field.size <= info.size);
            }

            for (std::size_t other = index + 1U; other < info.fields.size(); ++other) {
                CHECK(field.name != info.fields[other].name);
            }
        }
    }

} // namespace

TEST_CASE("typeInfo reports scalar metadata") {
    auto const info = delta::grfx::core::typeInfo<delta::grfx::core::f32>();

    CHECK(info.id == delta::grfx::core::typeId<delta::grfx::core::f32>());
    CHECK(info.name == "delta.grfx.core.f32");
    CHECK(info.size == sizeof(delta::grfx::core::f32));
    CHECK(info.alignment == alignof(delta::grfx::core::f32));
    CHECK(info.fields.empty());
}

TEST_CASE("typeInfo reports reflected fields") {
    auto const info = delta::grfx::core::typeInfo<test_types::Vec2>();

    CHECK(info.fields.size() == 2);

    CHECK(info.id == delta::grfx::core::typeId<test_types::Vec2>());
    CHECK(info.name == "test.Vec2");
    CHECK(info.size == sizeof(test_types::Vec2));
    CHECK(info.alignment == alignof(test_types::Vec2));

    CHECK(info.fields[0].name == "x");
    CHECK(info.fields[0].type_id == delta::grfx::core::typeId<delta::grfx::core::f32>());
    CHECK(info.fields[0].has_stable_offset);
    CHECK(info.fields[0].size == sizeof(delta::grfx::core::f32));
    CHECK(info.fields[0].alignment == alignof(delta::grfx::core::f32));
    CHECK(info.fields[0].const_address != nullptr);
    CHECK(info.fields[0].mutable_address != nullptr);

    CHECK(info.fields[1].name == "y");
    CHECK(info.fields[1].type_id == delta::grfx::core::typeId<delta::grfx::core::f32>());
    CHECK(info.fields[1].has_stable_offset);
    CHECK(info.fields[1].size == sizeof(delta::grfx::core::f32));
    CHECK(info.fields[1].alignment == alignof(delta::grfx::core::f32));
    CHECK(info.fields[1].const_address != nullptr);
    CHECK(info.fields[1].mutable_address != nullptr);

    test_types::Vec2 value{};
    auto const      *base_address = reinterpret_cast<std::byte const *>(&value);
    CHECK(
        info.fields[0].offset ==
        static_cast<delta::grfx::core::usize>(reinterpret_cast<std::byte const *>(&value.x) - base_address)
    );
    CHECK(
        info.fields[1].offset ==
        static_cast<delta::grfx::core::usize>(reinterpret_cast<std::byte const *>(&value.y) - base_address)
    );
}

TEST_CASE("reflection helpers find fields and expose raw field addresses") {
    using delta::grfx::core::f32;

    auto const info = delta::grfx::core::typeInfo<delta::grfx::math::Vec3>();

    CHECK(delta::grfx::core::hasField(info, "x"));
    CHECK(delta::grfx::core::findField(info, "missing") == nullptr);

    delta::grfx::core::FieldInfo const *y_field = delta::grfx::core::findField(info, "y");
    CHECK(y_field != nullptr);
    if (y_field == nullptr) {
        return;
    }

    delta::grfx::math::Vec3 value{1.0F, 2.0F, 3.0F};
    auto                   *mutable_y = static_cast<f32 *>(delta::grfx::core::fieldAddress(&value, *y_field));
    CHECK(*mutable_y == 2.0F);
    *mutable_y = 8.0F;
    CHECK(value.y == 8.0F);

    delta::grfx::math::Vec3 const const_value{4.0F, 5.0F, 6.0F};
    auto const                   *const_y = static_cast<f32 const *>(delta::grfx::core::fieldAddress(&const_value, *y_field));
    CHECK(*const_y == 5.0F);
}

TEST_CASE("fieldAddress rejects fields without address function or stable offset") {
    delta::grfx::core::FieldInfo const field{
        .name              = "opaque",
        .type_id           = delta::grfx::core::typeId<delta::grfx::core::f32>(),
        .size              = sizeof(delta::grfx::core::f32),
        .alignment         = alignof(delta::grfx::core::f32),
        .offset            = 0,
        .has_stable_offset = false,
        .mutable_address   = nullptr,
        .const_address     = nullptr,
    };

    delta::grfx::core::f32 value = 1.0F;
    CHECK(delta::grfx::core::fieldAddress(&value, field) == nullptr);
    CHECK(delta::grfx::core::fieldAddress(static_cast<delta::grfx::core::f32 const *>(&value), field) == nullptr);
}

TEST_CASE("declared reflected fields are non-empty unique and in bounds") {
    checkFieldsAreValid(delta::grfx::core::typeInfo<test_types::Vec2>());
    checkFieldsAreValid(delta::grfx::core::typeInfo<delta::grfx::math::Vec2>());
    checkFieldsAreValid(delta::grfx::core::typeInfo<delta::grfx::math::Vec3>());
    checkFieldsAreValid(delta::grfx::core::typeInfo<delta::grfx::math::Vec4>());
}

TEST_CASE("SO3 is reflected as an opaque math type") {
    auto const info = delta::grfx::core::typeInfo<delta::grfx::math::SO3>();

    CHECK(info.id == delta::grfx::core::typeId<delta::grfx::math::SO3>());
    CHECK(info.name == "delta.grfx.math.SO3");
    CHECK(info.fields.empty());
}
