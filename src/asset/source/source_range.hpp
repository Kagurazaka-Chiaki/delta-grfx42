#ifndef DELTA_GRFX_ASSET_SOURCE_SOURCE_RANGE_HPP
#define DELTA_GRFX_ASSET_SOURCE_SOURCE_RANGE_HPP

#include "core/types.hpp"

#include <string>

namespace delta::grfx::asset::source {

    // SourceRange 是 source-level 解释信息；GLB 初期可只填 source_path，byte range 后续补。
    struct SourceRange {
        std::string source_path;
        core::u64   byte_offset = 0;
        core::u64   byte_length = 0;
    };

    [[nodiscard]] inline bool hasByteRange(SourceRange const &range) noexcept {
        return range.byte_length > 0;
    }

} // namespace delta::grfx::asset::source

#endif // DELTA_GRFX_ASSET_SOURCE_SOURCE_RANGE_HPP
