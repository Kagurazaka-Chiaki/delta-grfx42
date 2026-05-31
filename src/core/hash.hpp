#ifndef DELTA_GRFX_CORE_HASH_HPP
#define DELTA_GRFX_CORE_HASH_HPP

#include "core/types.hpp"

#include <string_view>

namespace delta::grfx::core {

    using Hash64 = u64;

    // FNV-1a 64-bit hash
    constexpr Hash64 hashString64(std::string_view text) {
        Hash64 hash = 14695981039346656037ull;

        for (char c: text) {
            hash ^= static_cast<unsigned char>(c);
            hash *= 1099511628211ull;
        }

        return hash;
    }

} // namespace delta::grfx::core

#endif // DELTA_GRFX_CORE_HASH_HPP
