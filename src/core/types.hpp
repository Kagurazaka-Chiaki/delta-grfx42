#ifndef DELTA_GRFX_CORE_TYPES_HPP
#define DELTA_GRFX_CORE_TYPES_HPP

#include <cstddef>
#include <cstdint>

namespace delta::grfx::core {

    using u8  = std::uint8_t;
    using u16 = std::uint16_t;
    using u32 = std::uint32_t;
    using u64 = std::uint64_t;

    // usize：对象大小、数组长度、非负索引
    using usize = std::size_t;
    // isize：指针差值、有符号偏移
    using isize = std::ptrdiff_t;

    using i8  = std::int8_t;
    using i16 = std::int16_t;
    using i32 = std::int32_t;
    using i64 = std::int64_t;

    using f32 = float;
    using f64 = double;

} // namespace delta::grfx::core

#endif // DELTA_GRFX_CORE_TYPES_HPP
