#ifndef DELTA_GRFX_IO_JSON_MATH_JSON_HPP
#define DELTA_GRFX_IO_JSON_MATH_JSON_HPP

#include "core/result.hpp"
#include "math/vector.hpp"

#include <string_view>

#include "io/json.hpp"

namespace delta::grfx::io::json {

    [[nodiscard]] core::Status readVec2(Value const &value, std::string_view path, math::Vec2 &out);
    [[nodiscard]] core::Status readVec3(Value const &value, std::string_view path, math::Vec3 &out);
    [[nodiscard]] core::Status readVec4(Value const &value, std::string_view path, math::Vec4 &out);

    [[nodiscard]] core::Status optionalVec2(JsonObjectView const &object, std::string_view name, math::Vec2 &out);
    [[nodiscard]] core::Status optionalVec3(JsonObjectView const &object, std::string_view name, math::Vec3 &out);
    [[nodiscard]] core::Status optionalVec4(JsonObjectView const &object, std::string_view name, math::Vec4 &out);

    [[nodiscard]] Value vec2Json(math::Vec2 value);
    [[nodiscard]] Value vec3Json(math::Vec3 value);
    [[nodiscard]] Value vec4Json(math::Vec4 value);

} // namespace delta::grfx::io::json

#endif // DELTA_GRFX_IO_JSON_MATH_JSON_HPP
