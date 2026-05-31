#include "persist/scene/detail/entity_guid_json.hpp"

#include "core/result.hpp"
#include "scene/entity_guid_format.hpp"

#include <string>
#include <string_view>

namespace delta::grfx::persist::scene {
    namespace {

        [[nodiscard]] io::json::Value const *findField(io::json::Value const &object, std::string_view name) {
            if (!object.is_object()) {
                return nullptr;
            }
            auto const found = object.find(std::string{name});
            if (found == object.end()) {
                return nullptr;
            }
            return &*found;
        }

    } // namespace

    core::Status readEntityGuid(
        io::json::Value const   &value,
        std::string_view         context,
        grfx::scene::EntityGuid &guid
    ) {
        if (value.is_string()) {
            core::Result<grfx::scene::EntityGuid> const parsed =
                grfx::scene::parseEntityGuidString(value.get<std::string>());
            if (!core::ok(parsed)) {
                return core::fail(parsed.error().code, std::string{context} + ": " + parsed.error().message);
            }
            guid = *parsed;
            return {};
        }
        if (!value.is_object()) {
            return core::fail(core::ErrorCode::ParseError, std::string{context} + " must be a guid string or object.");
        }

        io::json::Value const *high_json = findField(value, "high");
        io::json::Value const *low_json  = findField(value, "low");
        if (high_json == nullptr || low_json == nullptr) {
            return core::fail(core::ErrorCode::ParseError, std::string{context} + " must contain high and low.");
        }

        core::Status status = io::json::readUnsigned(*high_json, std::string{context} + ".high", guid.high);
        if (!core::ok(status)) {
            return status;
        }
        status = io::json::readUnsigned(*low_json, std::string{context} + ".low", guid.low);
        if (!core::ok(status)) {
            return status;
        }
        if (!guid.isValid()) {
            return core::fail(core::ErrorCode::ParseError, std::string{context} + " must be non-zero.");
        }
        return {};
    }

    std::string entityGuidString(grfx::scene::EntityGuid guid) {
        return grfx::scene::entityGuidString(guid);
    }

} // namespace delta::grfx::persist::scene
