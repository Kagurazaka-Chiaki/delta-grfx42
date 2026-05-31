#ifndef DELTA_GRFX_MATH_REFLECTION_HPP
#define DELTA_GRFX_MATH_REFLECTION_HPP

#include "core/reflection.hpp"
#include "math/lie.hpp"
#include "math/vector.hpp"

#include <string_view>

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::math::Vec2> {
    static constexpr std::string_view kName = "delta.grfx.math.Vec2";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::math::Vec2::x>("x"),
        memberField<&delta::grfx::math::Vec2::y>("y")
    );
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::math::Vec3> {
    static constexpr std::string_view kName = "delta.grfx.math.Vec3";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::math::Vec3::x>("x"),
        memberField<&delta::grfx::math::Vec3::y>("y"),
        memberField<&delta::grfx::math::Vec3::z>("z")
    );
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::math::Vec4> {
    static constexpr std::string_view kName = "delta.grfx.math.Vec4";

    static inline auto const kFields = fieldList(
        memberField<&delta::grfx::math::Vec4::x>("x"),
        memberField<&delta::grfx::math::Vec4::y>("y"),
        memberField<&delta::grfx::math::Vec4::z>("z"),
        memberField<&delta::grfx::math::Vec4::w>("w")
    );
};

template<>
struct delta::grfx::core::TypeTraits<delta::grfx::math::SO3> {
    static constexpr std::string_view kName = "delta.grfx.math.SO3";
};

#endif // DELTA_GRFX_MATH_REFLECTION_HPP
