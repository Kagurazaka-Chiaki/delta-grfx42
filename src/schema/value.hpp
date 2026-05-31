#ifndef DELTA_GRFX_SCHEMA_VALUE_HPP
#define DELTA_GRFX_SCHEMA_VALUE_HPP

#include "core/types.hpp"

#include <string>
#include <variant>

namespace delta::grfx::schema {

    struct Vec3Value {
        core::f32 x = 0.0F;
        core::f32 y = 0.0F;
        core::f32 z = 0.0F;

        [[nodiscard]] bool operator==(Vec3Value const &) const noexcept = default;
    };

    struct Color3Value {
        core::f32 r = 1.0F;
        core::f32 g = 1.0F;
        core::f32 b = 1.0F;

        [[nodiscard]] bool operator==(Color3Value const &) const noexcept = default;
    };

    struct EnumValue {
        std::string id;

        [[nodiscard]] bool operator==(EnumValue const &) const noexcept = default;
    };

    struct AssetRefValue {
        std::string uri;
        core::u64   id = 0;

        [[nodiscard]] bool operator==(AssetRefValue const &) const noexcept = default;
    };

    using PropertyValue =
        std::variant<bool, core::i64, core::f32, Vec3Value, Color3Value, std::string, EnumValue, AssetRefValue>;

    enum class PropertyValueKind {
        Bool,
        Int,
        Float,
        Vec3,
        Color3,
        String,
        Text,
        Enum,
        AssetRef,
    };

} // namespace delta::grfx::schema

#endif // DELTA_GRFX_SCHEMA_VALUE_HPP
