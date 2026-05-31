#include "geometry/geometry.hpp"
#include "math/vector.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::geometry {
    namespace {

        template<class LhsT, class RhsT>
        concept Addable = requires(LhsT lhs, RhsT rhs) {
            lhs + rhs;
        };

        TEST_CASE("point aliases use the default scalar type") {
            CHECK(sizeof(Point2) == sizeof(Point2f));
            CHECK(sizeof(Point3d) == sizeof(core::f64) * 3);
        }

        TEST_CASE("point supports construction indexing and equality") {
            Point3f value{1.0F, 2.0F, 3.0F};

            CHECK(value(0) == 1.0F);
            CHECK(value[1] == 2.0F);
            CHECK(value(2) == 3.0F);

            value[0] = 4.0F;
            value(1) = 5.0F;
            value[2] = 6.0F;
            CHECK(value == Point3f{4.0F, 5.0F, 6.0F});

            Point3f const from_vec{
                math::Vec3f{4.0F, 5.0F, 6.0F}
            };
            CHECK(from_vec == value);
        }

        TEST_CASE("point vector arithmetic preserves point semantics") {
            Point3f const     point{1.0F, 2.0F, 3.0F};
            math::Vec3f const offset{4.0F, 5.0F, 6.0F};

            CHECK(point + offset == Point3f{5.0F, 7.0F, 9.0F});
            CHECK(offset + point == Point3f{5.0F, 7.0F, 9.0F});
            CHECK(point - offset == Point3f{-3.0F, -3.0F, -3.0F});
            CHECK(Point3f{5.0F, 7.0F, 9.0F} - point == offset);

            Point3f value = point;
            value += offset;
            CHECK(value == Point3f{5.0F, 7.0F, 9.0F});
            value -= offset;
            CHECK(value == point);

            static_assert(!Addable<Point3f, Point3f>);
        }

    } // namespace
} // namespace delta::grfx::geometry
