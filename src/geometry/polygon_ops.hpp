#ifndef DELTA_GRFX_GEOMETRY_POLYGON_OPS_HPP
#define DELTA_GRFX_GEOMETRY_POLYGON_OPS_HPP

#include "geometry/point_ops.hpp" // IWYU pragma: keep
#include "geometry/polygon.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector/vec_ops.hpp"

#include <cstddef>

namespace delta::grfx::geometry {

    /*
     * 2D 多边形有向面积，使用 shoelace formula。
     * 顶点按逆时针排列时面积为正，顺时针排列时面积为负。
     *
     * A_s = 1/2 * sum_i (x_i * y_{i+1} - x_{i+1} * y_i)
     */
    template<class T>
    [[nodiscard]] constexpr T signedArea(Polygon<T, 2> const &polygon) noexcept {
        T          result{};
        auto const vertex_count = polygon.vertices.size();
        if (vertex_count < 3) {
            return result;
        }

        for (std::size_t index = 0; index < vertex_count; ++index) {
            Point<T, 2> const &current = polygon.vertices[index];
            Point<T, 2> const &next    = polygon.vertices[(index + 1) % vertex_count];
            result += current[0] * next[1] - next[0] * current[1];
        }
        return result / T{2};
    }

    /*
     * 2D 多边形普通面积是有向面积的绝对值。
     *
     * A = |A_s|
     */
    template<class T>
    [[nodiscard]] constexpr T area(Polygon<T, 2> const &polygon) noexcept {
        return math::abs(signedArea(polygon));
    }

    /*
     * 2D 多边形质心。对每条边 (p_i, p_{i+1}) 累加局部叉积权重。
     *
     * cross_i = x_i * y_{i+1} - x_{i+1} * y_i
     * C = 1/(6 * A_s) * sum_i ((p_i + p_{i+1}) * cross_i)
     *
     * 这里 twice_area = sum_i cross_i = 2 * A_s，因此实现中的分母是 3 * twice_area。
     * 当多边形退化到近零面积时，返回顶点算术平均，避免除以近零面积。
     */
    template<class T>
    [[nodiscard]] constexpr Point<T, 2> centroid(Polygon<T, 2> const &polygon) noexcept {
        Point<T, 2> result{};
        auto const  vertex_count = polygon.vertices.size();
        if (vertex_count == 0) {
            return result;
        }

        T twice_area{};
        for (std::size_t index = 0; index < vertex_count; ++index) {
            Point<T, 2> const &current = polygon.vertices[index];
            Point<T, 2> const &next    = polygon.vertices[(index + 1) % vertex_count];
            T const            cross   = current[0] * next[1] - next[0] * current[1];
            twice_area += cross;
            result[0] += (current[0] + next[0]) * cross;
            result[1] += (current[1] + next[1]) * cross;
        }

        if (math::isNearlyZero(twice_area)) {
            for (Point<T, 2> const &vertex: polygon.vertices) {
                result.coords += vertex.coords;
            }
            result.coords /= static_cast<T>(vertex_count);
            return result;
        }

        result.coords /= T{3} * twice_area;
        return result;
    }

    /*
     * 点在 2D 多边形内测试，使用 ray casting / even-odd rule。
     * 从点向 +X 方向发射射线，穿过边的次数为奇数则在内部，偶数则在外部。
     *
     * 边界判断：
     * cross(ab, ap) = 0 且 dot(ap, b - p) >= 0，说明 p 在线段 ab 上。
     *
     * 射线与边的交点：
     * x_intersect = a.x + (b.x - a.x) * (p.y - a.y) / (b.y - a.y)
     */
    template<class T>
    [[nodiscard]] constexpr bool contains(Polygon<T, 2> const &polygon, Point<T, 2> point, T epsilon = math::kEpsilonV<T>) noexcept {
        auto const vertex_count = polygon.vertices.size();
        if (vertex_count < 3) {
            return false;
        }

        bool inside = false;
        for (std::size_t index = 0, previous = vertex_count - 1; index < vertex_count; previous = index++) {
            Point<T, 2> const &a     = polygon.vertices[previous];
            Point<T, 2> const &b     = polygon.vertices[index];
            auto const         ab    = b - a;
            auto const         ap    = point - a;
            T const            cross = ab.x * ap.y - ab.y * ap.x;
            T const            dot   = math::dot(ap, b - point);
            if (math::isNearlyZero(cross, epsilon) && dot >= -epsilon) {
                return true;
            }

            bool const crosses = ((a[1] > point[1]) != (b[1] > point[1])) &&
                                 (point[0] < (b[0] - a[0]) * (point[1] - a[1]) / (b[1] - a[1]) + a[0]);
            if (crosses) {
                inside = !inside;
            }
        }
        return inside;
    }

} // namespace delta::grfx::geometry

#endif // DELTA_GRFX_GEOMETRY_POLYGON_OPS_HPP
