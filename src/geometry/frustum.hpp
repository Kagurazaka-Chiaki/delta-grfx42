#ifndef DELTA_GRFX_GEOMETRY_FRUSTUM_HPP
#define DELTA_GRFX_GEOMETRY_FRUSTUM_HPP

#include "geometry/plane.hpp"
#include "geometry/plane_ops.hpp"
#include "geometry/point.hpp"
#include "math/lie/se3.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector/vec3.hpp"
#include "math/vector/vec_ops.hpp"

#include <array>
#include <cmath>
#include <cstddef>

namespace delta::grfx::geometry {

    enum class FrustumCorner {
        NearBottomLeft,
        NearBottomRight,
        NearTopRight,
        NearTopLeft,
        FarBottomLeft,
        FarBottomRight,
        FarTopRight,
        FarTopLeft,
    };

    enum class FrustumPlane {
        Near,
        Far,
        Left,
        Right,
        Top,
        Bottom,
    };

    struct PerspectiveFrustumDesc {
        math::SE3    local_to_world{};
        math::Scalar vertical_fov_y = math::kHalfPi;
        math::Scalar aspect_ratio   = 1.0F;
        math::Scalar near_plane     = 0.1F;
        math::Scalar far_plane      = 1000.0F;
    };

    struct OrthographicFrustumDesc {
        math::SE3    local_to_world{};
        math::Scalar vertical_size = 2.0F;
        math::Scalar aspect_ratio  = 1.0F;
        math::Scalar near_plane    = 0.1F;
        math::Scalar far_plane     = 1000.0F;
    };

    class Frustum {
      public:
        [[nodiscard]] static Frustum fromPerspective(PerspectiveFrustumDesc const &desc) noexcept {
            math::Scalar const near_half_height = std::tan(desc.vertical_fov_y * math::Scalar{0.5}) * desc.near_plane;
            math::Scalar const near_half_width  = near_half_height * desc.aspect_ratio;
            math::Scalar const far_half_height  = std::tan(desc.vertical_fov_y * math::Scalar{0.5}) * desc.far_plane;
            math::Scalar const far_half_width   = far_half_height * desc.aspect_ratio;

            Frustum frustum{};
            frustum.corners_ = {
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{-near_half_width, -near_half_height, -desc.near_plane}),
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{near_half_width, -near_half_height, -desc.near_plane}),
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{near_half_width, near_half_height, -desc.near_plane}),
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{-near_half_width, near_half_height, -desc.near_plane}),
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{-far_half_width, -far_half_height, -desc.far_plane}),
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{far_half_width, -far_half_height, -desc.far_plane}),
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{far_half_width, far_half_height, -desc.far_plane}),
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{-far_half_width, far_half_height, -desc.far_plane}),
            };

            Point3 const inside = Point3{(nearCenter(frustum.corners_).coords + farCenter(frustum.corners_).coords) * math::Scalar{0.5}};

            frustum.planes_ = {
                planeFacingInside(
                    frustum.corner(FrustumCorner::NearBottomLeft),
                    frustum.corner(FrustumCorner::NearBottomRight),
                    frustum.corner(FrustumCorner::NearTopRight),
                    inside
                ),
                planeFacingInside(
                    frustum.corner(FrustumCorner::FarBottomRight),
                    frustum.corner(FrustumCorner::FarBottomLeft),
                    frustum.corner(FrustumCorner::FarTopLeft),
                    inside
                ),
                planeFacingInside(
                    frustum.corner(FrustumCorner::FarBottomLeft),
                    frustum.corner(FrustumCorner::NearBottomLeft),
                    frustum.corner(FrustumCorner::NearTopLeft),
                    inside
                ),
                planeFacingInside(
                    frustum.corner(FrustumCorner::NearBottomRight),
                    frustum.corner(FrustumCorner::FarBottomRight),
                    frustum.corner(FrustumCorner::FarTopRight),
                    inside
                ),
                planeFacingInside(
                    frustum.corner(FrustumCorner::NearTopLeft),
                    frustum.corner(FrustumCorner::NearTopRight),
                    frustum.corner(FrustumCorner::FarTopRight),
                    inside
                ),
                planeFacingInside(
                    frustum.corner(FrustumCorner::FarBottomLeft),
                    frustum.corner(FrustumCorner::FarBottomRight),
                    frustum.corner(FrustumCorner::NearBottomRight),
                    inside
                ),
            };

            return frustum;
        }

        [[nodiscard]] static Frustum fromOrthographic(OrthographicFrustumDesc const &desc) noexcept {
            math::Scalar const half_height = desc.vertical_size * math::Scalar{0.5};
            math::Scalar const half_width  = half_height * desc.aspect_ratio;

            Frustum frustum{};
            frustum.corners_ = {
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{-half_width, -half_height, -desc.near_plane}),
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{half_width, -half_height, -desc.near_plane}),
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{half_width, half_height, -desc.near_plane}),
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{-half_width, half_height, -desc.near_plane}),
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{-half_width, -half_height, -desc.far_plane}),
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{half_width, -half_height, -desc.far_plane}),
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{half_width, half_height, -desc.far_plane}),
                pointFromLocal(desc.local_to_world, math::Vec<math::Scalar, 3>{-half_width, half_height, -desc.far_plane}),
            };

            Point3 const inside = Point3{
                (nearCenter(frustum.corners_).coords + farCenter(frustum.corners_).coords) / math::Scalar{2}
            };

            frustum.planes_ = {
                planeFacingInside(
                    frustum.corner(FrustumCorner::NearBottomLeft),
                    frustum.corner(FrustumCorner::NearBottomRight),
                    frustum.corner(FrustumCorner::NearTopRight),
                    inside
                ),
                planeFacingInside(
                    frustum.corner(FrustumCorner::FarBottomRight),
                    frustum.corner(FrustumCorner::FarBottomLeft),
                    frustum.corner(FrustumCorner::FarTopLeft),
                    inside
                ),
                planeFacingInside(
                    frustum.corner(FrustumCorner::FarBottomLeft),
                    frustum.corner(FrustumCorner::NearBottomLeft),
                    frustum.corner(FrustumCorner::NearTopLeft),
                    inside
                ),
                planeFacingInside(
                    frustum.corner(FrustumCorner::NearBottomRight),
                    frustum.corner(FrustumCorner::FarBottomRight),
                    frustum.corner(FrustumCorner::FarTopRight),
                    inside
                ),
                planeFacingInside(
                    frustum.corner(FrustumCorner::NearTopLeft),
                    frustum.corner(FrustumCorner::NearTopRight),
                    frustum.corner(FrustumCorner::FarTopRight),
                    inside
                ),
                planeFacingInside(
                    frustum.corner(FrustumCorner::FarBottomLeft),
                    frustum.corner(FrustumCorner::FarBottomRight),
                    frustum.corner(FrustumCorner::NearBottomRight),
                    inside
                ),
            };

            return frustum;
        }

        [[nodiscard]] Point3 corner(FrustumCorner corner) const noexcept {
            return corners_[static_cast<std::size_t>(corner)];
        }

        [[nodiscard]] Plane3 plane(FrustumPlane plane) const noexcept {
            return planes_[static_cast<std::size_t>(plane)];
        }

        [[nodiscard]] std::array<Point3, 8> const &corners() const noexcept {
            return corners_;
        }

        [[nodiscard]] std::array<Plane3, 6> const &planes() const noexcept {
            return planes_;
        }

      private:
        [[nodiscard]] static Point3 pointFromLocal(math::SE3 local_to_world, math::Vec<math::Scalar, 3> point) noexcept {
            return Point3{local_to_world.transformPoint(point)};
        }

        [[nodiscard]] static Point3 nearCenter(std::array<Point3, 8> const &corners) noexcept {
            return Point3{
                (corners[0].coords + corners[1].coords + corners[2].coords + corners[3].coords) / math::Scalar{4}
            };
        }

        [[nodiscard]] static Point3 farCenter(std::array<Point3, 8> const &corners) noexcept {
            return Point3{
                (corners[4].coords + corners[5].coords + corners[6].coords + corners[7].coords) / math::Scalar{4}
            };
        }

        [[nodiscard]] static Plane3 planeFacingInside(Point3 a, Point3 b, Point3 c, Point3 inside) noexcept {
            Plane3 plane = planeFromPoints(a, b, c);
            if (signedDistance(plane, inside) < math::Scalar{0}) {
                plane.normal   = -plane.normal;
                plane.distance = -plane.distance;
            }
            return plane;
        }

        std::array<Point3, 8> corners_{};
        std::array<Plane3, 6> planes_{};
    };

} // namespace delta::grfx::geometry

#endif // DELTA_GRFX_GEOMETRY_FRUSTUM_HPP
