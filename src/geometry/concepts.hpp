#ifndef DELTA_GRFX_GEOMETRY_CONCEPTS_HPP
#define DELTA_GRFX_GEOMETRY_CONCEPTS_HPP

#include "math/scalar/concepts.hpp"

#include <cstddef>
#include <type_traits>

namespace delta::grfx::geometry {

    template<class T, std::size_t N>
    struct Point;

    template<class T, std::size_t N>
    struct Segment;

    template<class T, std::size_t N>
    struct Ray;

    template<class T, std::size_t N>
    struct Line;

    template<class T, std::size_t N>
    struct Triangle;

    template<class T, std::size_t N>
    struct Polygon;

    template<typename T>
    struct IsPoint : std::false_type {};

    template<class T, std::size_t N>
    struct IsPoint<Point<T, N>> : std::true_type {};

    template<typename T>
    concept PointLike = IsPoint<std::remove_cvref_t<T>>::value;

    template<typename T>
    concept FloatingPointLike = PointLike<T> && math::FloatingScalarLike<typename std::remove_cvref_t<T>::ValueType>;

} // namespace delta::grfx::geometry

#endif // DELTA_GRFX_GEOMETRY_CONCEPTS_HPP
