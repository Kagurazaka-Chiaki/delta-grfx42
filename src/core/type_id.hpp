#ifndef DELTA_GRFX_CORE_TYPE_ID_HPP
#define DELTA_GRFX_CORE_TYPE_ID_HPP

#include "core/hash.hpp"
#include "core/types.hpp"

#include <string>
#include <string_view>
#include <type_traits>

namespace delta::grfx::core {

    class TypeId {
      public:
        constexpr TypeId() = default;

        constexpr explicit TypeId(u64 value)
            : value_(value) {
        }

        constexpr u64 value() const {
            return value_;
        }

        constexpr bool isValid() const {
            return value_ != 0;
        }

        friend constexpr bool operator==(TypeId lhs, TypeId rhs) = default;

      private:
        u64 value_ = 0;
    };

    template<typename T>
    struct TypeTraits;

    template<typename T>
    consteval TypeId typeId() {
        return TypeId(hashString64(TypeTraits<std::remove_cvref_t<T>>::kName));
    }

    template<>
    struct TypeTraits<bool> {
        static constexpr std::string_view kName = "delta.grfx.core.bool";
    };

    template<>
    struct TypeTraits<u8> {
        static constexpr std::string_view kName = "delta.grfx.core.u8";
    };

    template<>
    struct TypeTraits<u16> {
        static constexpr std::string_view kName = "delta.grfx.core.u16";
    };

    template<>
    struct TypeTraits<u32> {
        static constexpr std::string_view kName = "delta.grfx.core.u32";
    };

    template<>
    struct TypeTraits<u64> {
        static constexpr std::string_view kName = "delta.grfx.core.u64";
    };

    template<>
    struct TypeTraits<i8> {
        static constexpr std::string_view kName = "delta.grfx.core.i8";
    };

    template<>
    struct TypeTraits<i16> {
        static constexpr std::string_view kName = "delta.grfx.core.i16";
    };

    template<>
    struct TypeTraits<i32> {
        static constexpr std::string_view kName = "delta.grfx.core.i32";
    };

    template<>
    struct TypeTraits<i64> {
        static constexpr std::string_view kName = "delta.grfx.core.i64";
    };

    template<>
    struct TypeTraits<f32> {
        static constexpr std::string_view kName = "delta.grfx.core.f32";
    };

    template<>
    struct TypeTraits<f64> {
        static constexpr std::string_view kName = "delta.grfx.core.f64";
    };

    template<>
    struct TypeTraits<std::string> {
        static constexpr std::string_view kName = "std.string";
    };

} // namespace delta::grfx::core

#endif // DELTA_GRFX_CORE_TYPE_ID_HPP
