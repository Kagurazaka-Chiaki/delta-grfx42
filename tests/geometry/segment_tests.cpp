#include "geometry/geometry.hpp"
#include "math/vector.hpp"

#include <doctest/doctest.h>

#include <type_traits>

namespace delta::grfx::geometry {
    namespace {

        TEST_CASE("segment stores two endpoints") {
            Segment3f const segment{
                Point3f{1.0F, 2.0F, 3.0F},
                Point3f{4.0F, 5.0F, 6.0F},
            };

            CHECK(segment.a == Point3f{1.0F, 2.0F, 3.0F});
            CHECK(segment.b == Point3f{4.0F, 5.0F, 6.0F});
        }

        TEST_CASE("ray stores origin and direction") {
            Ray3f const ray{
                Point3f{1.0F, 2.0F, 3.0F},
                math::Vec3f{0.0F, 1.0F, 0.0F},
            };

            CHECK(ray.origin == Point3f{1.0F, 2.0F, 3.0F});
            CHECK(ray.direction == math::Vec3f{0.0F, 1.0F, 0.0F});
        }

        TEST_CASE("line stores point and direction") {
            Line3f const line{
                Point3f{1.0F, 2.0F, 3.0F},
                math::Vec3f{1.0F, 0.0F, 0.0F},
            };

            CHECK(line.point == Point3f{1.0F, 2.0F, 3.0F});
            CHECK(line.direction == math::Vec3f{1.0F, 0.0F, 0.0F});
        }

        TEST_CASE("line primitive aliases expose value type and dimension") {
            static_assert(std::is_same_v<Segment3f::ValueType, core::f32>);
            static_assert(std::is_same_v<Ray3f::ValueType, core::f32>);
            static_assert(std::is_same_v<Line3f::ValueType, core::f32>);

            CHECK(Segment3f::kDimension == 3U);
            CHECK(Ray3f::kDimension == 3U);
            CHECK(Line3f::kDimension == 3U);
        }

    } // namespace
} // namespace delta::grfx::geometry
