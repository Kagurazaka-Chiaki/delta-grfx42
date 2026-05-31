#include "math/vector/vec3.hpp"
#include "math/vector/vec3_ops.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::math {
    namespace {

        TEST_CASE("vec3 ops header exposes cross product directly") {
            CHECK(cross(Vec<float, 3>{1.0F, 0.0F, 0.0F}, Vec<float, 3>{0.0F, 1.0F, 0.0F}) == Vec<float, 3>{0.0F, 0.0F, 1.0F});
        }

    } // namespace
} // namespace delta::grfx::math
