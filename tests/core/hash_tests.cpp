#include "core/hash.hpp"

#include <doctest/doctest.h>

TEST_CASE("hashString64 is deterministic") {
    CHECK(delta::grfx::core::hashString64("") == 14695981039346656037ull);
    CHECK(delta::grfx::core::hashString64("hello") == 0xa430d84680aabd0bull);
    CHECK(delta::grfx::core::hashString64("test.StableThing") == delta::grfx::core::hashString64("test.StableThing"));
}
