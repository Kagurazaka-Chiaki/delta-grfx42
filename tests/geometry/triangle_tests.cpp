#include "geometry/geometry.hpp"
#include "math/vector.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::geometry {
    namespace {

        TEST_CASE("triangle centroid and 2d area work") {
            Triangle2f const triangle{
                Point2f{0.0F, 0.0F},
                Point2f{6.0F, 0.0F},
                Point2f{0.0F, 6.0F},
            };

            CHECK(centroid(triangle) == Point2f{2.0F, 2.0F});
            CHECK(area(triangle) == 18.0F);
            CHECK(area(triangle, TriangleAreaMethod::Default) == 18.0F);
            CHECK(area(triangle, TriangleAreaMethod::Cross) == 18.0F);
            CHECK(area(triangle, TriangleAreaMethod::Heron) == doctest::Approx(18.0F));
            auto const center_barycentric = barycentric(triangle, centroid(triangle));
            CHECK(center_barycentric.x == doctest::Approx(1.0F / 3.0F));
            CHECK(center_barycentric.y == doctest::Approx(1.0F / 3.0F));
            CHECK(center_barycentric.z == doctest::Approx(1.0F / 3.0F));
            CHECK(barycentric(triangle, triangle.a) == math::Vec3f{1.0F, 0.0F, 0.0F});
            CHECK(area(Triangle2f{triangle.a, triangle.c, triangle.b}) == 18.0F);
        }

        TEST_CASE("triangle 3d area and normal work") {
            Triangle3f const triangle{
                Point3f{0.0F, 0.0F, 0.0F},
                Point3f{1.0F, 0.0F, 0.0F},
                Point3f{0.0F, 1.0F, 0.0F},
            };

            CHECK(area(triangle) == 0.5F);
            CHECK(area(triangle, TriangleAreaMethod::Default) == 0.5F);
            CHECK(area(triangle, TriangleAreaMethod::Cross) == 0.5F);
            CHECK(area(triangle, TriangleAreaMethod::Heron) == doctest::Approx(0.5F));
            CHECK(normal(triangle) == math::Vec3f{0.0F, 0.0F, 1.0F});
            CHECK(area(Triangle3f{triangle.a, triangle.a, triangle.c}) == 0.0F);
            CHECK(area(Triangle3f{triangle.a, triangle.a, triangle.c}, TriangleAreaMethod::Heron) == doctest::Approx(0.0F));
            CHECK(barycentric(triangle, triangle.b) == math::Vec3f{0.0F, 1.0F, 0.0F});
            CHECK(barycentric(Triangle3f{triangle.a, triangle.a, triangle.c}, triangle.a) == math::Vec3f{});
            CHECK(normal(Triangle3f{triangle.a, triangle.a, triangle.c}) == math::Vec3f{});
        }

    } // namespace
} // namespace delta::grfx::geometry
