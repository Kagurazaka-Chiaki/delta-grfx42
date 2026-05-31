#include "math/linalg.hpp"
#include "math/matrix.hpp"
#include "math/vector.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::math {
    namespace {

        TEST_CASE("householder constructs a 2d reflection matrix") {
            auto const matrix = householder(Vec2{0.0F, 1.0F});
            CHECK(matrix.has_value());
            if (!matrix.has_value()) {
                return;
            }

            CHECK(isNearlyEqual(*matrix, Mat2x2{
                                             {1.0F,  0.0F},
                                             {0.0F, -1.0F},
            }));
        }

        TEST_CASE("householder matrix matches vector reflect") {
            Vec2 const value{1.0F, -1.0F};
            Vec2 const normal{0.0F, 1.0F};

            auto const matrix    = householder(normal);
            auto const reflected = reflect(value, normal);
            CHECK(matrix.has_value());
            CHECK(reflected.has_value());
            if (!matrix.has_value() || !reflected.has_value()) {
                return;
            }

            CHECK(isNearlyEqual(*matrix * value, *reflected));
        }

        TEST_CASE("householder reflects across a 3d coordinate plane") {
            auto const matrix = householder(Vec3{1.0F, 0.0F, 0.0F});
            CHECK(matrix.has_value());
            if (!matrix.has_value()) {
                return;
            }

            CHECK(isNearlyEqual(*matrix * Vec3{2.0F, 3.0F, 4.0F}, Vec3{-2.0F, 3.0F, 4.0F}));
        }

        TEST_CASE("householder rejects zero normal") {
            CHECK_FALSE(householder(Vec3{}).has_value());
        }

    } // namespace
} // namespace delta::grfx::math
