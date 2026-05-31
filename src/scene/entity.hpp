#ifndef DELTA_GRFX_SCENE_ENTITY_HPP
#define DELTA_GRFX_SCENE_ENTITY_HPP

#include "core/types.hpp"

#include <limits>

namespace delta::grfx::scene {

    inline constexpr core::u32 kInvalidEntityIndex = std::numeric_limits<core::u32>::max();

    // EntityId 是当前 World 内的运行时句柄，只用于快速查表和 stale handle 检测。
    struct EntityId {
        core::u32 index      = kInvalidEntityIndex;
        core::u32 generation = 0;

        [[nodiscard]] constexpr bool isValid() const noexcept {
            return index != kInvalidEntityIndex && generation != 0;
        }
    };

    [[nodiscard]] constexpr bool operator==(EntityId lhs, EntityId rhs) noexcept {
        return lhs.index == rhs.index && lhs.generation == rhs.generation;
    }

    [[nodiscard]] constexpr bool operator!=(EntityId lhs, EntityId rhs) noexcept {
        return !(lhs == rhs);
    }

    // EntityGuid 是持久身份，用于保存、AI 命令、diff、审计和跨会话引用。
    struct EntityGuid {
        core::u64 high = 0;
        core::u64 low  = 0;

        [[nodiscard]] constexpr bool isValid() const noexcept {
            return high != 0 || low != 0;
        }
    };

    [[nodiscard]] constexpr bool operator==(EntityGuid lhs, EntityGuid rhs) noexcept {
        return lhs.high == rhs.high && lhs.low == rhs.low;
    }

    [[nodiscard]] constexpr bool operator!=(EntityGuid lhs, EntityGuid rhs) noexcept {
        return !(lhs == rhs);
    }

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_ENTITY_HPP
