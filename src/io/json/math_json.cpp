#include "io/json/math_json.hpp"

#include "core/result.hpp"

#include <string>
#include <string_view>

namespace delta::grfx::io::json {
    namespace {

        template<typename VecT>
        [[nodiscard]] core::Status readVec(Value const &value, std::string_view path, VecT &out) {
            constexpr std::size_t kSize = VecT::kDimension;
            if (!value.is_array() || value.size() != kSize) {
                return core::fail(
                    core::ErrorCode::ParseError,
                    std::string{path} + " must be a " + std::to_string(kSize) + "-number array."
                );
            }

            for (std::size_t index = 0; index < kSize; ++index) {
                core::Status const status =
                    readFloat(value[index], std::string{path} + "[" + std::to_string(index) + "]", out[index]);
                if (!core::ok(status)) {
                    return status;
                }
            }
            return {};
        }

        template<typename VecT>
        [[nodiscard]] core::Status optionalVec(JsonObjectView const &object, std::string_view name, VecT &out) {
            Value const *field = object.optionalField(name);
            if (field == nullptr) {
                return {};
            }
            return readVec(*field, object.fieldPath(name), out);
        }

    } // namespace

    core::Status readVec2(Value const &value, std::string_view path, math::Vec2 &out) {
        return readVec(value, path, out);
    }

    core::Status readVec3(Value const &value, std::string_view path, math::Vec3 &out) {
        return readVec(value, path, out);
    }

    core::Status readVec4(Value const &value, std::string_view path, math::Vec4 &out) {
        return readVec(value, path, out);
    }

    core::Status optionalVec2(JsonObjectView const &object, std::string_view name, math::Vec2 &out) {
        return optionalVec(object, name, out);
    }

    core::Status optionalVec3(JsonObjectView const &object, std::string_view name, math::Vec3 &out) {
        return optionalVec(object, name, out);
    }

    core::Status optionalVec4(JsonObjectView const &object, std::string_view name, math::Vec4 &out) {
        return optionalVec(object, name, out);
    }

    Value vec2Json(math::Vec2 value) {
        return Value::array({value.x, value.y});
    }

    Value vec3Json(math::Vec3 value) {
        return Value::array({value.x, value.y, value.z});
    }

    Value vec4Json(math::Vec4 value) {
        return Value::array({value.x, value.y, value.z, value.w});
    }

} // namespace delta::grfx::io::json
