#ifndef DELTA_GRFX_GEOMETRY_TRIANGLE_OPS_HPP
#define DELTA_GRFX_GEOMETRY_TRIANGLE_OPS_HPP

#include "geometry/point_ops.hpp" // IWYU pragma: keep
#include "geometry/triangle.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector/vec3_ops.hpp"
#include "math/vector/vec_ops.hpp"

#include <cmath>
#include <cstddef>

namespace delta::grfx::geometry {

    enum class TriangleAreaMethod {
        Default,
        Heron,
        Cross,
    };

    /*
     * 计算三角形重心点。
     *
     * G = (a + b + c) / 3
     */
    template<class T, std::size_t N>
    [[nodiscard]] constexpr Point<T, N> centroid(Triangle<T, N> triangle) noexcept {
        return Point<T, N>{(triangle.a.coords + triangle.b.coords + triangle.c.coords) / T{3}};
    }

    /*
     * 计算点相对三角形的重心坐标。
     *
     * ab = b - a, ac = c - a, ap = p - a
     *
     * d00 = dot(ab, ab)
     * d01 = dot(ab, ac)
     * d11 = dot(ac, ac)
     * d20 = dot(ap, ab)
     * d21 = dot(ap, ac)
     * D   = d00 * d11 - d01 * d01
     *
     * v = (d11 * d20 - d01 * d21) / D
     * w = (d00 * d21 - d01 * d20) / D
     * u = 1 - v - w
     *
     * p = u * a + v * b + w * c
     */
    template<class T, std::size_t N>
    [[nodiscard]] constexpr math::Vec<T, 3> barycentric(Triangle<T, N> triangle, Point<T, N> point) noexcept {
        auto const ab = triangle.b - triangle.a;
        auto const ac = triangle.c - triangle.a;
        auto const ap = point - triangle.a;

        T const d00         = math::dot(ab, ab);
        T const d01         = math::dot(ab, ac);
        T const d11         = math::dot(ac, ac);
        T const d20         = math::dot(ap, ab);
        T const d21         = math::dot(ap, ac);
        T const denominator = d00 * d11 - d01 * d01;

        if (math::isNearlyZero(denominator)) {
            return math::Vec<T, 3>{};
        }

        T const v = (d11 * d20 - d01 * d21) / denominator;
        T const w = (d00 * d21 - d01 * d20) / denominator;
        T const u = T{1} - v - w;
        return math::Vec<T, 3>{u, v, w};
    }

    namespace detail {

        /*
         * 根据海伦公式计算三角形面积。
         *
         * s = (ab + bc + ca) / 2
         * A = sqrt(s * (s - ab) * (s - bc) * (s - ca))
         */
        template<class T, std::size_t N>
        [[nodiscard]] T areaByHeron(Triangle<T, N> triangle) noexcept {
            T const ab = math::length(triangle.b - triangle.a);
            T const bc = math::length(triangle.c - triangle.b);
            T const ca = math::length(triangle.a - triangle.c);
            T const sp = (ab + bc + ca) / T{2};
            T const A2 = sp * (sp - ab) * (sp - bc) * (sp - ca);
            return std::sqrt(math::maximum(A2, T{0}));
        }

        /*
         * 根据二维叉积标量的绝对值返回二维三角形面积。
         *
         * A = 1/2 * abs((b - a).x * (c - a).y - (b - a).y * (c - a).x)
         */
        template<class T>
        [[nodiscard]] constexpr T areaByCross(Triangle<T, 2> triangle) noexcept {
            auto const ab = triangle.b - triangle.a;
            auto const ac = triangle.c - triangle.a;
            return math::abs(ab.x * ac.y - ab.y * ac.x) / T{2};
        }

        /*
         * 根据两条边向量叉积的长度返回三维三角形面积。
         *
         * A = 1/2 * length(cross(b - a, c - a))
         */
        template<class T>
        [[nodiscard]] T areaByCross(Triangle<T, 3> triangle) noexcept {
            return math::length(math::cross(triangle.b - triangle.a, triangle.c - triangle.a)) / T{2};
        }

    } // namespace detail

    template<class T>
    [[nodiscard]] T area(Triangle<T, 2> triangle, TriangleAreaMethod method = TriangleAreaMethod::Default) noexcept {
        switch (method) {
            case TriangleAreaMethod::Heron:
                return detail::areaByHeron(triangle);
            case TriangleAreaMethod::Default:
            case TriangleAreaMethod::Cross:
                return detail::areaByCross(triangle);
        }
        return detail::areaByCross(triangle);
    }

    template<class T>
    [[nodiscard]] T area(Triangle<T, 3> triangle, TriangleAreaMethod method = TriangleAreaMethod::Default) noexcept {
        switch (method) {
            case TriangleAreaMethod::Heron:
                return detail::areaByHeron(triangle);
            case TriangleAreaMethod::Default:
            case TriangleAreaMethod::Cross:
                return detail::areaByCross(triangle);
        }
        return detail::areaByCross(triangle);
    }

    /*
     * 计算三维三角形的单位法向量。
     *
     * n = normalize(cross(b - a, c - a))
     */
    template<class T>
    [[nodiscard]] math::Vec<T, 3> normal(Triangle<T, 3> triangle) noexcept {
        return math::normalized(math::cross(triangle.b - triangle.a, triangle.c - triangle.a));
    }

} // namespace delta::grfx::geometry

#endif // DELTA_GRFX_GEOMETRY_TRIANGLE_OPS_HPP
