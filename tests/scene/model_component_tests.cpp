#include "scene/component/transform/component.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include "feature/model/component.hpp"

namespace delta::grfx::scene {
    namespace {

        TEST_CASE("world stores compact model component") {
            World world;

            EntityId const entity = world.createEntity("Model");
            world.setComponent(entity, TransformComponent{});

            ModelComponent component{};
            component.model = asset::model::assetModelAssetRef("content://models/Avocado.glb");
            component.scene = 2U;
            world.setComponent(entity, component);

            CHECK(world.hasComponent<ModelComponent>(entity));
            CHECK(world.component<ModelComponent>(entity).enabled);
            CHECK(world.component<ModelComponent>(entity).scene == 2U);
            CHECK(world.component<ModelComponent>(entity).model.canonical_uri == "content://models/Avocado.glb");

            CHECK(world.removeComponent<ModelComponent>(entity));
            CHECK_FALSE(world.hasComponent<ModelComponent>(entity));
        }

        TEST_CASE("model component defaults to enabled default scene") {
            ModelComponent component{};

            CHECK(component.enabled);
            CHECK(component.scene == 0U);
            CHECK(component.model.canonical_uri.empty());
            CHECK(component.model.asset_id == asset::AssetId{});
        }

    } // namespace
} // namespace delta::grfx::scene
