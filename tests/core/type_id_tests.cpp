#include "core/hash.hpp"
#include "core/type_id.hpp"

#include <doctest/doctest.h>

#include <string_view>

namespace test_types {

    struct StableThing {
    };

} // namespace test_types

template<>
struct delta::grfx::core::TypeTraits<test_types::StableThing> {
    static constexpr std::string_view kName = "test.StableThing";
};

TEST_CASE("TypeId defaults to invalid and compares by value") {
    constexpr delta::grfx::core::TypeId invalid;
    constexpr delta::grfx::core::TypeId first(42);
    constexpr delta::grfx::core::TypeId second(42);
    constexpr delta::grfx::core::TypeId other(7);

    CHECK_FALSE(invalid.isValid());
    CHECK(first.isValid());
    CHECK(first.value() == 42);
    CHECK(first == second);
    CHECK(first != other);
}

TEST_CASE("typeId uses explicit TypeTraits names") {
    constexpr auto id = delta::grfx::core::typeId<test_types::StableThing>();

    CHECK(id.isValid());
    CHECK(id == delta::grfx::core::TypeId(delta::grfx::core::hashString64("test.StableThing")));
    CHECK(id == delta::grfx::core::typeId<test_types::StableThing const &>());
}
