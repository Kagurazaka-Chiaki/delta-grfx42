#ifndef DELTA_GRFX_GEOMETRY_POLYGON_HPP
#define DELTA_GRFX_GEOMETRY_POLYGON_HPP

#include "core/types.hpp"
#include "geometry/point.hpp"

#include <cstddef>
#include <vector>

namespace delta::grfx::geometry {

    template<class T, std::size_t N>
    struct Polygon {
        static_assert(N > 0);
        static_assert(math::ScalarLike<T>);

        using ValueType                         = T;
        static constexpr std::size_t kDimension = N;

        std::vector<Point<T, N>> vertices;

        [[nodiscard]] bool operator==(Polygon const &) const = default;
    };

    using Polygon2 = Polygon<math::Scalar, 2>;
    using Polygon3 = Polygon<math::Scalar, 3>;

    using Polygon2f = Polygon<core::f32, 2>;
    using Polygon3f = Polygon<core::f32, 3>;

    using Polygon2d = Polygon<core::f64, 2>;
    using Polygon3d = Polygon<core::f64, 3>;

} // namespace delta::grfx::geometry

#endif // DELTA_GRFX_GEOMETRY_POLYGON_HPP
