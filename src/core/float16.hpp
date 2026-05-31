#ifndef DELTA_GRFX_CORE_FLOAT16_HPP
#define DELTA_GRFX_CORE_FLOAT16_HPP

#include "core/types.hpp"

#include <bit>

namespace delta::grfx::core {

    [[nodiscard]] inline u16 floatToHalfBits(f32 value) noexcept {
        u32 const bits = std::bit_cast<u32>(value);
        u32 const sign = (bits >> 16U) & 0x8000U;
        i32       exp  = static_cast<i32>((bits >> 23U) & 0xFFU) - 127 + 15;
        u32       mant = bits & 0x7FFFFFU;

        if (exp <= 0) {
            if (exp < -10) {
                return static_cast<u16>(sign);
            }
            mant = (mant | 0x800000U) >> static_cast<u32>(1 - exp);
            return static_cast<u16>(sign | ((mant + 0x1000U) >> 13U));
        }
        if (exp >= 31) {
            return static_cast<u16>(sign | 0x7C00U);
        }

        return static_cast<u16>(sign | (static_cast<u32>(exp) << 10U) | ((mant + 0x1000U) >> 13U));
    }

} // namespace delta::grfx::core

#endif // DELTA_GRFX_CORE_FLOAT16_HPP
