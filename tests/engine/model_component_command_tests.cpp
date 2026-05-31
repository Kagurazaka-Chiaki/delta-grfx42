#include "asset/asset_id.hpp"
#include "command/core/command.hpp"
#include "command/core/context.hpp"
#include "command/core/history.hpp"
#include "command/property/schema_set_property.hpp"
#include "scene/schema.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <memory>

#include "feature/builtin.hpp"
#include "feature/model/component.hpp"
#include "schema/runtime/registry.hpp"
#include "schema/value.hpp"

namespace delta::grfx::command {
    namespace {

        TEST_CASE("schema property command switches model URI") {
            feature::BuiltinFeatureCatalog const &features = feature::builtinFeatureCatalog();

            schema::SchemaRegistry registry;
            scene::registerComponentSchemas(registry, features.sceneComponentRegistry());

            scene::World          world;
            scene::EntityId const entity = world.createEntity("Model");

            scene::ModelComponent component{};
            component.model = asset::model::assetModelAssetRef("content://models/A.glb", asset::AssetId{10U});
            world.setComponent(entity, component);

            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            CommandHistory history;
            auto           command = std::make_unique<SchemaSetPropertyCommand>(
                registry,
                features.sceneComponentRegistry(),
                features.componentCommandBindings(),
                entity,
                "scene.model",
                "scene.model.model",
                schema::PropertyValue{
                    schema::AssetRefValue{"content://models/A.glb", 10U}
            },
                schema::PropertyValue{schema::AssetRefValue{"content://models/B.glb", 22U}}
            );

            CHECK(hasFlag(history.execute(std::move(command), context), CommandChangeFlags::StaticMesh));
            CHECK(world.component<scene::ModelComponent>(entity).model.canonical_uri == "content://models/B.glb");
            CHECK(world.component<scene::ModelComponent>(entity).model.asset_id == asset::AssetId{22U});

            CHECK(hasFlag(history.undo(context), CommandChangeFlags::StaticMesh));
            CHECK(world.component<scene::ModelComponent>(entity).model.canonical_uri == "content://models/A.glb");
            CHECK(world.component<scene::ModelComponent>(entity).model.asset_id == asset::AssetId{10U});
        }

    } // namespace
} // namespace delta::grfx::command
