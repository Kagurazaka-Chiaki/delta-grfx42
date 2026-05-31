#include "asset/asset_uri.hpp"

#include "core/hash.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

namespace delta::grfx::asset {
    namespace {

        constexpr std::string_view kSchemeSeparator = "://";

        [[nodiscard]] bool isValidSchemeCharacter(char c) noexcept {
            unsigned char const value = static_cast<unsigned char>(c);
            return std::islower(value) != 0 || std::isdigit(value) != 0 || c == '_' || c == '-';
        }

        [[nodiscard]] bool isWindowsDrivePath(std::string_view path) noexcept {
            unsigned char const drive = path.empty() ? 0 : static_cast<unsigned char>(path.front());
            return path.size() >= 2 && std::isalpha(drive) != 0 && path[1] == ':';
        }

        [[nodiscard]] bool containsInvalidPathSegment(std::string_view path) noexcept {
            std::size_t segment_start = 0;
            while (segment_start <= path.size()) {
                std::size_t const      segment_end = path.find('/', segment_start);
                std::string_view const segment =
                    segment_end == std::string_view::npos
                        ? path.substr(segment_start)
                        : path.substr(segment_start, segment_end - segment_start);

                if (segment.empty() || segment == "." || segment == "..") {
                    return true;
                }

                if (segment_end == std::string_view::npos) {
                    break;
                }

                segment_start = segment_end + 1;
            }

            return false;
        }

        [[nodiscard]] bool isValidAssetScheme(std::string_view scheme) noexcept {
            return !scheme.empty() && std::ranges::all_of(scheme, isValidSchemeCharacter);
        }

        [[nodiscard]] std::string normalizeAssetPath(std::string_view path) {
            std::string result{path};
            std::ranges::replace(result, '\\', '/');
            return result;
        }

        [[nodiscard]] bool isValidAssetPath(std::string_view path) noexcept {
            if (path.empty() || path.front() == '/' || isWindowsDrivePath(path)) {
                return false;
            }

            return !containsInvalidPathSegment(path);
        }

    } // namespace

    std::string canonicalAssetUri(std::string_view scheme, std::string_view path) {
        std::string result;
        result.reserve(scheme.size() + kSchemeSeparator.size() + path.size());
        result.append(scheme);
        result.append(kSchemeSeparator);
        result.append(path);
        return result;
    }

    AssetSchemeParseResult AssetScheme::parse(std::string_view scheme) {
        if (!isValidAssetScheme(scheme)) {
            return core::fail(
                core::ErrorCode::InvalidArgument,
                "Asset URI scheme must be non-empty and contain only lowercase letters, digits, '_' or '-'."
            );
        }

        return AssetScheme{.value = std::string{scheme}};
    }

    AssetPathParseResult AssetPath::parse(std::string_view path) {
        std::string normalized_path = normalizeAssetPath(path);
        if (!isValidAssetPath(normalized_path)) {
            return core::fail(
                core::ErrorCode::InvalidArgument,
                "Asset URI path must be relative, non-empty, and cannot contain '.', '..', or drive segments."
            );
        }

        return AssetPath{.value = std::move(normalized_path)};
    }

    AssetPathParseResult AssetPath::parseDirectory(std::string_view path) {
        std::string normalized_path = normalizeAssetPath(path);
        if (!normalized_path.empty() && !isValidAssetPath(normalized_path)) {
            return core::fail(
                core::ErrorCode::InvalidArgument,
                "Asset directory path must be relative and cannot contain '.', '..', or drive segments."
            );
        }

        return AssetPath{.value = std::move(normalized_path)};
    }

    AssetParseResult AssetUri::parse(std::string_view uri) {
        std::size_t const separator_index = uri.find(kSchemeSeparator);
        if (separator_index == std::string_view::npos) {
            return core::fail(core::ErrorCode::ParseError, "Asset URI must contain '://'.");
        }

        AssetSchemeParseResult scheme_result = AssetScheme::parse(uri.substr(0, separator_index));
        if (!core::ok(scheme_result)) {
            return core::fail(std::move(scheme_result.error()));
        }

        AssetPathParseResult path_result = AssetPath::parse(
            uri.substr(separator_index + kSchemeSeparator.size())
        );
        if (!core::ok(path_result)) {
            return core::fail(std::move(path_result.error()));
        }

        std::string const canonical_uri = canonicalAssetUri(scheme_result->value, path_result->value);

        return AssetUri{
            .scheme        = std::move(scheme_result->value),
            .path          = std::move(path_result->value),
            .canonical_uri = canonical_uri,
            .id            = AssetId{core::hashString64(canonical_uri)},
        };
    }

} // namespace delta::grfx::asset
