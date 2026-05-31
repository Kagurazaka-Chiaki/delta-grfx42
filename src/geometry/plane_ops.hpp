#ifndef DELTA_GRFX_GEOMETRY_PLANE_OPS_HPP
#define DELTA_GRFX_GEOMETRY_PLANE_OPS_HPP

#include "geometry/plane.hpp"
#include "geometry/point.hpp"
#include "geometry/point_ops.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector/vec3.hpp"
#include "math/vector/vec3_ops.hpp"
#include "math/vector/vec_ops.hpp"

namespace delta::grfx::geometry {

    /*
     * 计算点到平面的有符号距离。
     *
     * 平面使用隐式方程：
     *
     *     dot(n, x) + d = 0
     *
     * 当 n 是单位法线时，点 p 的有符号距离为：
     *
     *     signed_distance = dot(n, p) + d
     *
     * 返回值为正表示点位于法线指向的一侧，为负表示位于反方向一侧。
     */
    [[nodiscard]] inline math::Scalar signedDistance(Plane3 const &plane, Point3 point) noexcept {
        return math::dot(plane.normal, point.coords) + plane.distance;
    }

    /*
     * 通过平面上一点和法线构造平面。
     *
     * 先把输入法线归一化为单位法线 n，再令平面经过点 p：
     *
     *     dot(n, x) + d = 0
     *     dot(n, p) + d = 0
     *     d = -dot(n, p)
     */
    [[nodiscard]] inline Plane3 planeFromPointNormal(Point3 point, math::Vec<math::Scalar, 3> normal) noexcept {
        math::Vec<math::Scalar, 3> const unit_normal = math::normalized(normal);
        return Plane3{unit_normal, -math::dot(unit_normal, point.coords)};
    }

    /*
     * 通过三个点构造平面。
     *
     * 三点 a、b、c 确定两条边向量：
     *
     *     ab = b - a
     *     ac = c - a
     *
     * 平面法线由叉积给出：
     *
     *     n = ab x ac
     *
     * 然后复用点法式构造平面。
     */
    [[nodiscard]] inline Plane3 planeFromPoints(Point3 a, Point3 b, Point3 c) noexcept {
        return planeFromPointNormal(a, math::cross(b - a, c - a));
    }

} // namespace delta::grfx::geometry

#endif // DELTA_GRFX_GEOMETRY_PLANE_OPS_HPP
