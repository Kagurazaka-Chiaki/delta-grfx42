#ifndef DELTA_GRFX_MATH_VECTOR_VEC_HPP
#define DELTA_GRFX_MATH_VECTOR_VEC_HPP

#include "math/scalar/concepts.hpp"
#include "math/vector/concepts.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <initializer_list>

namespace delta::grfx::math {

    template<class T, std::size_t N>
    struct Vec {
        static_assert(N > 0);
        static_assert(ArithmeticScalarLike<T>);

        using ValueType                         = T;
        static constexpr std::size_t kDimension = N;

        std::array<T, N> data{};

        constexpr Vec() noexcept = default;

        constexpr Vec(std::initializer_list<T> values) noexcept {
            std::size_t index = 0;
            for (T value: values) {
                if (index >= data.size()) {
                    break;
                }
                data[index] = value;
                ++index;
            }
        }

        [[nodiscard]] constexpr T &operator()(std::size_t index) noexcept {
            assert(index < N);
            return data[index];
        }

        [[nodiscard]] constexpr T const &operator()(std::size_t index) const noexcept {
            assert(index < N);
            return data[index];
        }

        [[nodiscard]] constexpr T &operator[](std::size_t index) noexcept {
            return (*this)(index);
        }

        [[nodiscard]] constexpr T const &operator[](std::size_t index) const noexcept {
            return (*this)(index);
        }

        [[nodiscard]] constexpr bool operator==(Vec const &) const noexcept = default;
    };

} // namespace delta::grfx::math

#endif // DELTA_GRFX_MATH_VECTOR_VEC_HPP
