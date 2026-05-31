#include "scene/entity_guid_format.hpp"

#include "core/result.hpp"
#include "core/types.hpp"

#include <cstddef>
#include <limits>
#include <string>
#include <string_view>

namespace delta::grfx::scene {
    namespace {

        [[nodiscard]] core::Result<core::u64> parseUnsignedGuidPart(std::string_view text) {
            if (text.empty()) {
                return core::fail(core::ErrorCode::ParseError, "Entity guid part must not be empty.");
            }

            core::u64 result = 0;
            for (char const ch: text) {
                if (ch < '0' || ch > '9') {
                    return core::fail(core::ErrorCode::ParseError, "Entity guid string must use decimal integers.");
                }

                core::u64 const digit = static_cast<core::u64>(ch - '0');
                if (result > (std::numeric_limits<core::u64>::max() - digit) / 10U) {
                    return core::fail(core::ErrorCode::ParseError, "Entity guid part overflows u64.");
                }
                result = result * 10U + digit;
            }
            return result;
        }

    } // namespace

    std::size_t SceneEntityGuidHash::operator()(EntityGuid guid) const noexcept {
        std::size_t seed = static_cast<std::size_t>(guid.high);
        seed ^= static_cast<std::size_t>(guid.low) + 0x9e3779b97f4a7c15ULL + (seed << 6U) + (seed >> 2U);
        return seed;
    }

    core::Result<EntityGuid> parseEntityGuidString(std::string_view text) {
        std::size_t const separator = text.find(':');
        if (separator == std::string_view::npos || separator == 0U || separator + 1U >= text.size()) {
            return core::fail(core::ErrorCode::ParseError, "Entity guid string must use '<high>:<low>'.");
        }

        core::Result<core::u64> const high = parseUnsignedGuidPart(text.substr(0, separator));
        if (!core::ok(high)) {
            return core::fail(high.error());
        }

        core::Result<core::u64> const low = parseUnsignedGuidPart(text.substr(separator + 1U));
        if (!core::ok(low)) {
            return core::fail(low.error());
        }

        EntityGuid const guid{
            .high = *high,
            .low  = *low,
        };
        if (!guid.isValid()) {
            return core::fail(core::ErrorCode::ParseError, "Entity guid must be non-zero.");
        }
        return guid;
    }

    std::string entityGuidString(EntityGuid guid) {
        return std::to_string(guid.high) + ":" + std::to_string(guid.low);
    }

} // namespace delta::grfx::scene
