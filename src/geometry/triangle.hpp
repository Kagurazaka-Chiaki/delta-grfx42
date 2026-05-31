#ifndef DELTA_GRFX_GEOMETRY_TRIANGLE_HPP
#define DELTA_GRFX_GEOMETRY_TRIANGLE_HPP

#include "core/types.hpp"
#include "geometry/point.hpp"

#include <cstddef>

namespace delta::grfx::geometry {

    template<class T, std::size_t N>
    struct Triangle {
        static_assert(N > 0);
        static_assert(math::ScalarLike<T>);

        using ValueType                         = T;
        static constexpr std::size_t kDimension = N;

        Point<T, N> a{};
        Point<T, N> b{};
        Point<T, N> c{};

        [[nodiscard]] constexpr bool operator==(Triangle const &) const noexcept = default;
    };

    using Triangle2 = Triangle<math::Scalar, 2>;
    using Triangle3 = Triangle<math::Scalar, 3>;

    using Triangle2f = Triangle<core::f32, 2>;
    using Triangle3f = Triangle<core::f32, 3>;

    using Triangle2d = Triangle<core::f64, 2>;
    using Triangle3d = Triangle<core::f64, 3>;

} // namespace delta::grfx::geometry

#endif // DELTA_GRFX_GEOMETRY_TRIANGLE_HPP
