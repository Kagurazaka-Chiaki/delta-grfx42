#ifndef DELTA_GRFX_ASSET_SOURCE_SOURCE_URI_HPP
#define DELTA_GRFX_ASSET_SOURCE_SOURCE_URI_HPP

#include <filesystem>
#include <string>
#include <utility>

namespace delta::grfx::asset::source {

    // SourceUri 保留 source asset 的逻辑 URI 与本地解析路径，供 provenance/diagnostic 引用。
    struct SourceUri {
        std::string           canonical_uri;
        std::filesystem::path resolved_path;
    };

    [[nodiscard]] inline SourceUri sourceUri(std::string canonical_uri, std::filesystem::path resolved_path = {}) {
        return SourceUri{
            .canonical_uri = std::move(canonical_uri),
            .resolved_path = std::move(resolved_path),
        };
    }

    [[nodiscard]] inline bool isValid(SourceUri const &uri) noexcept {
        return !uri.canonical_uri.empty();
    }

} // namespace delta::grfx::asset::source

#endif // DELTA_GRFX_ASSET_SOURCE_SOURCE_URI_HPP
