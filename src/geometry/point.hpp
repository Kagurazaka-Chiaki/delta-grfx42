#ifndef DELTA_GRFX_GEOMETRY_POINT_HPP
#define DELTA_GRFX_GEOMETRY_POINT_HPP

#include "core/types.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector/vec.hpp"
#include "math/vector/vec2.hpp" // IWYU pragma: keep
#include "math/vector/vec3.hpp" // IWYU pragma: keep

#include <cassert>
#include <cstddef>
#include <initializer_list>

namespace delta::grfx::geometry {

    template<class T, std::size_t N>
    struct Point {
        static_assert(N > 0);
        static_assert(math::ScalarLike<T>);

        using ValueType                         = T;
        static constexpr std::size_t kDimension = N;

        math::Vec<T, N> coords{};

        constexpr Point() noexcept = default;

        constexpr Point(std::initializer_list<T> values) noexcept
            : coords(values) {
        }

        explicit constexpr Point(math::Vec<T, N> coordinates) noexcept
            : coords(coordinates) {
        }

        [[nodiscard]] constexpr T &operator()(std::size_t index) noexcept {
            assert(index < N);
            return coords[index];
        }

        [[nodiscard]] constexpr T const &operator()(std::size_t index) const noexcept {
            assert(index < N);
            return coords[index];
        }

        [[nodiscard]] constexpr T &operator[](std::size_t index) noexcept {
            return (*this)(index);
        }

        [[nodiscard]] constexpr T const &operator[](std::size_t index) const noexcept {
            return (*this)(index);
        }

        [[nodiscard]] constexpr bool operator==(Point const &) const noexcept = default;
    };

    using Point2 = Point<math::Scalar, 2>;
    using Point3 = Point<math::Scalar, 3>;

    using Point2f = Point<core::f32, 2>;
    using Point3f = Point<core::f32, 3>;

    using Point2d = Point<core::f64, 2>;
    using Point3d = Point<core::f64, 3>;

} // namespace delta::grfx::geometry

#endif // DELTA_GRFX_GEOMETRY_POINT_HPP
