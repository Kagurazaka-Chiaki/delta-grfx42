#ifndef DELTA_GRFX_GEOMETRY_SEGMENT_HPP
#define DELTA_GRFX_GEOMETRY_SEGMENT_HPP

#include "core/types.hpp"
#include "geometry/point.hpp"

#include <cstddef>

namespace delta::grfx::geometry {

    template<class T, std::size_t N>
    struct Segment {
        static_assert(N > 0);
        static_assert(math::ScalarLike<T>);

        using ValueType                         = T;
        static constexpr std::size_t kDimension = N;

        Point<T, N> a{};
        Point<T, N> b{};

        [[nodiscard]] constexpr bool operator==(Segment const &) const noexcept = default;
    };

    /*
     * Ray 表达从 origin 沿 direction 延伸的半无限射线。
     * direction 不强制归一化，但语义上不应为零向量；归一化和退化检查留给算法层处理。
     */
    template<class T, std::size_t N>
    struct Ray {
        static_assert(N > 0);
        static_assert(math::ScalarLike<T>);

        using ValueType                         = T;
        static constexpr std::size_t kDimension = N;

        Point<T, N>     origin{};
        math::Vec<T, N> direction{};

        [[nodiscard]] constexpr bool operator==(Ray const &) const noexcept = default;
    };

    /*
     * Line 表达经过 point、沿 direction 双向无限延伸的直线。
     * direction 不强制归一化，但语义上不应为零向量；归一化和退化检查留给算法层处理。
     */
    template<class T, std::size_t N>
    struct Line {
        static_assert(N > 0);
        static_assert(math::ScalarLike<T>);

        using ValueType                         = T;
        static constexpr std::size_t kDimension = N;

        Point<T, N>     point{};
        math::Vec<T, N> direction{};

        [[nodiscard]] constexpr bool operator==(Line const &) const noexcept = default;
    };

    using Segment2 = Segment<math::Scalar, 2>;
    using Segment3 = Segment<math::Scalar, 3>;

    using Segment2f = Segment<core::f32, 2>;
    using Segment3f = Segment<core::f32, 3>;

    using Segment2d = Segment<core::f64, 2>;
    using Segment3d = Segment<core::f64, 3>;

    using Ray2 = Ray<math::Scalar, 2>;
    using Ray3 = Ray<math::Scalar, 3>;

    using Ray2f = Ray<core::f32, 2>;
    using Ray3f = Ray<core::f32, 3>;

    using Ray2d = Ray<core::f64, 2>;
    using Ray3d = Ray<core::f64, 3>;

    using Line2 = Line<math::Scalar, 2>;
    using Line3 = Line<math::Scalar, 3>;

    using Line2f = Line<core::f32, 2>;
    using Line3f = Line<core::f32, 3>;

    using Line2d = Line<core::f64, 2>;
    using Line3d = Line<core::f64, 3>;

} // namespace delta::grfx::geometry

#endif // DELTA_GRFX_GEOMETRY_SEGMENT_HPP
