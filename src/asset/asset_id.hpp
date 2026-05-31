#ifndef DELTA_GRFX_ASSET_ASSET_ID_HPP
#define DELTA_GRFX_ASSET_ASSET_ID_HPP

#include "core/types.hpp"

namespace delta::grfx::asset {

    struct AssetId {
        core::u64 value = 0;

        [[nodiscard]] bool isValid() const noexcept {
            return value != 0;
        }
    };

    [[nodiscard]] constexpr bool operator==(AssetId lhs, AssetId rhs) noexcept {
        return lhs.value == rhs.value;
    }

    [[nodiscard]] constexpr bool operator!=(AssetId lhs, AssetId rhs) noexcept {
        return !(lhs == rhs);
    }

} // namespace delta::grfx::asset

#endif // DELTA_GRFX_ASSET_ASSET_ID_HPP
