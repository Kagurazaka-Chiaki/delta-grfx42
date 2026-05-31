#include "asset/model/model_address.hpp"

#include <doctest/doctest.h>

TEST_CASE("ModelAddress joins source URI and fact fragment") {
    delta::grfx::asset::model::ModelAddress const address =
        delta::grfx::asset::model::modelAddress("content://models/DamagedHelmet.glb", "#material[0]");

    CHECK(delta::grfx::asset::model::isValid(address));
    CHECK(address.value == "content://models/DamagedHelmet.glb#material[0]");
}
