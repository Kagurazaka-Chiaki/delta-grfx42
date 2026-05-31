#include "geometry/geometry.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::geometry {
    namespace {

        TEST_CASE("polygon area and centroid work for simple 2d shapes") {
            Polygon2f const rectangle{
                {
                 Point2f{0.0F, 0.0F},
                 Point2f{4.0F, 0.0F},
                 Point2f{4.0F, 2.0F},
                 Point2f{0.0F, 2.0F},
                 }
            };

            CHECK(signedArea(rectangle) == 8.0F);
            CHECK(area(rectangle) == 8.0F);
            CHECK(centroid(rectangle) == Point2f{2.0F, 1.0F});

            Polygon2f const reversed{
                {
                 Point2f{0.0F, 0.0F},
                 Point2f{0.0F, 2.0F},
                 Point2f{4.0F, 2.0F},
                 Point2f{4.0F, 0.0F},
                 }
            };
            CHECK(signedArea(reversed) == -8.0F);
            CHECK(area(reversed) == 8.0F);
            CHECK(centroid(reversed) == Point2f{2.0F, 1.0F});
        }

        TEST_CASE("polygon contains handles interior exterior and boundary points") {
            Polygon2f const triangle{
                {
                 Point2f{0.0F, 0.0F},
                 Point2f{4.0F, 0.0F},
                 Point2f{0.0F, 4.0F},
                 }
            };

            CHECK(contains(triangle, Point2f{1.0F, 1.0F}));
            CHECK_FALSE(contains(triangle, Point2f{3.0F, 3.0F}));
            CHECK(contains(triangle, Point2f{2.0F, 0.0F}));
            CHECK(contains(triangle, Point2f{0.0F, 0.0F}));
        }

        TEST_CASE("polygon handles insufficient and degenerate input") {
            Polygon2f const line{
                {
                 Point2f{0.0F, 0.0F},
                 Point2f{2.0F, 0.0F},
                 }
            };
            CHECK(signedArea(line) == 0.0F);
            CHECK(area(line) == 0.0F);
            CHECK(centroid(line) == Point2f{1.0F, 0.0F});
            CHECK_FALSE(contains(line, Point2f{1.0F, 0.0F}));

            Polygon2f const repeated{
                {
                 Point2f{0.0F, 0.0F},
                 Point2f{2.0F, 0.0F},
                 Point2f{4.0F, 0.0F},
                 }
            };
            CHECK(centroid(repeated) == Point2f{2.0F, 0.0F});

            Polygon2f const empty{};
            CHECK(centroid(empty) == Point2f{});
        }

    } // namespace
} // namespace delta::grfx::geometry
