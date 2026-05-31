#include "render/item/model_item.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <vector>

#include "feature/model/component.hpp"
#include "feature/model/render_extract.hpp"

namespace delta::grfx::render {
    namespace {

        TEST_CASE("model extraction emits enabled model items") {
            scene::World          world;
            scene::EntityId const entity = world.createEntity("Model");

            scene::TransformComponent transform{};
            transform.translation = {1.0F, 2.0F, 3.0F};
            world.setComponent(entity, transform);

            scene::ModelComponent model{};
            model.model = asset::model::assetModelAssetRef("content://models/Avocado.glb");
            model.scene = 1U;
            world.setComponent(entity, model);

            std::vector<ModelRenderItem> items = extractModelRenderItems(world);

            CHECK(items.size() == 1U);
            if (items.empty()) {
                return;
            }
            CHECK(items[0].entity == entity);
            CHECK(items[0].model.canonical_uri == "content://models/Avocado.glb");
            CHECK(items[0].scene == 1U);
            CHECK(items[0].local_to_world(0, 3) == 1.0F);
            CHECK(items[0].local_to_world(1, 3) == 2.0F);
            CHECK(items[0].local_to_world(2, 3) == 3.0F);
        }

        TEST_CASE("model extraction skips disabled or untransformed entities") {
            scene::World world;

            scene::EntityId const disabled = world.createEntity("Disabled");
            world.setComponent(disabled, scene::TransformComponent{});
            scene::ModelComponent disabled_model{};
            disabled_model.enabled = false;
            disabled_model.model   = asset::model::assetModelAssetRef("content://models/Disabled.glb");
            world.setComponent(disabled, disabled_model);

            scene::EntityId const missing_transform = world.createEntity("MissingTransform");
            scene::ModelComponent model{};
            model.model = asset::model::assetModelAssetRef("content://models/NoTransform.glb");
            world.setComponent(missing_transform, model);

            CHECK(extractModelRenderItems(world).empty());
        }

    } // namespace
} // namespace delta::grfx::render
