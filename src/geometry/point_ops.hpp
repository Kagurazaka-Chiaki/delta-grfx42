#ifndef DELTA_GRFX_GEOMETRY_POINT_OPS_HPP
#define DELTA_GRFX_GEOMETRY_POINT_OPS_HPP

#include "geometry/point.hpp"
#include "math/vector/vec_ops.hpp" // IWYU pragma: keep

#include <cstddef>

namespace delta::grfx::geometry {

    template<class T, std::size_t N>
    [[nodiscard]] constexpr math::Vec<T, N> operator-(Point<T, N> lhs, Point<T, N> rhs) noexcept {
        return lhs.coords - rhs.coords;
    }

    template<class T, std::size_t N>
    [[nodiscard]] constexpr Point<T, N> operator+(Point<T, N> point, math::Vec<T, N> offset) noexcept {
        return Point<T, N>{point.coords + offset};
    }

    template<class T, std::size_t N>
    [[nodiscard]] constexpr Point<T, N> operator+(math::Vec<T, N> offset, Point<T, N> point) noexcept {
        return point + offset;
    }

    template<class T, std::size_t N>
    [[nodiscard]] constexpr Point<T, N> operator-(Point<T, N> point, math::Vec<T, N> offset) noexcept {
        return Point<T, N>{point.coords - offset};
    }

    template<class T, std::size_t N>
    constexpr Point<T, N> &operator+=(Point<T, N> &point, math::Vec<T, N> offset) noexcept {
        point = point + offset;
        return point;
    }

    template<class T, std::size_t N>
    constexpr Point<T, N> &operator-=(Point<T, N> &point, math::Vec<T, N> offset) noexcept {
        point = point - offset;
        return point;
    }

} // namespace delta::grfx::geometry

#endif // DELTA_GRFX_GEOMETRY_POINT_OPS_HPP
