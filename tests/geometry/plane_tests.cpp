#include "geometry/plane.hpp"
#include "geometry/plane_ops.hpp"
#include "geometry/point.hpp"
#include "math/vector.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::geometry {
    namespace {

        TEST_CASE("Plane can be built from point and normal") {
            Plane3 const plane = planeFromPointNormal(
                Point3{0.0F, 0.0F, 2.0F},
                math::Vec3{0.0F, 0.0F, 2.0F}
            );

            CHECK(math::isNearlyEqual(plane.normal, math::Vec3{0.0F, 0.0F, 1.0F}));
            CHECK(plane.distance == doctest::Approx(-2.0F));
        }

        TEST_CASE("Plane signed distance follows normal direction") {
            Plane3 const plane = planeFromPointNormal(
                Point3{0.0F, 0.0F, 2.0F},
                math::Vec3{0.0F, 0.0F, 1.0F}
            );
            Point3 const point_on_plane{0.0F, 0.0F, 2.0F};
            Point3 const point_in_front{0.0F, 0.0F, 3.0F};
            Point3 const point_behind{0.0F, 0.0F, 1.0F};

            CHECK(signedDistance(plane, point_on_plane) == doctest::Approx(0.0F));
            CHECK(signedDistance(plane, point_in_front) > 0.0F);
            CHECK(signedDistance(plane, point_behind) < 0.0F);
        }

        TEST_CASE("Plane from points uses right-hand winding") {
            Plane3 const plane = planeFromPoints(
                Point3{0.0F, 0.0F, 0.0F},
                Point3{1.0F, 0.0F, 0.0F},
                Point3{0.0F, 1.0F, 0.0F}
            );

            CHECK(math::isNearlyEqual(plane.normal, math::Vec3{0.0F, 0.0F, 1.0F}));
            CHECK(plane.distance == doctest::Approx(0.0F));
        }

        TEST_CASE("Plane supports default comparison") {
            Plane3 const lhs{
                math::Vec3{0.0F, 0.0F, 1.0F},
                -2.0F
            };
            Plane3 const rhs{
                math::Vec3{0.0F, 0.0F, 1.0F},
                -2.0F
            };

            CHECK(lhs == rhs);
        }

    } // namespace
} // namespace delta::grfx::geometry
