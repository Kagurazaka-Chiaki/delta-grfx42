#include "core/result.hpp"
#include "scene/component/hierarchy/component.hpp"
#include "scene/component/identity/component.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/hierarchy.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>

#include "coordinate/space.hpp"
#include "feature/static_mesh/component.hpp"
#include "io/json.hpp"
#include "persist/scene/scene_file.hpp"

namespace delta::grfx::persist::scene {
    using ::delta::grfx::scene::buildSceneTreeSnapshot;
    using ::delta::grfx::scene::EntityGuid;
    using ::delta::grfx::scene::HierarchyComponent;
    using ::delta::grfx::scene::IdentityComponent;
    using ::delta::grfx::scene::SceneTreeSnapshot;
    using ::delta::grfx::scene::StaticMeshComponent;
    using ::delta::grfx::scene::TransformComponent;

    namespace {

        [[nodiscard]] std::filesystem::path testFile(std::string const &name) {
            std::error_code       error_code;
            std::filesystem::path root = std::filesystem::temp_directory_path(error_code);
            if (error_code) {
                root = std::filesystem::current_path(error_code);
            }
            return root / name;
        }

        void writeText(std::filesystem::path const &path, std::string const &text) {
            std::ofstream file(path, std::ios::binary);
            file << text;
        }

        TEST_CASE("loadSceneFile loads an empty scene") {
            std::filesystem::path const path = testFile("delta_grfx_empty_scene.scene.json");
            writeText(path, R"({
  "format": "delta-grfx.scene",
  "version": 1,
  "entities": []
})");

            grfx::scene::World world;
            core::Status const status = loadSceneFile(world, path);

            CHECK(core::ok(status));
            CHECK(world.entities().empty());
        }

        TEST_CASE("loadSceneFile loads identity and transform components") {
            std::filesystem::path const path = testFile("delta_grfx_transform_scene.scene.json");
            writeText(path, R"({
  "format": "delta-grfx.scene",
  "version": 1,
  "entities": [
    {
      "guid": "0:10",
      "name": "Moved",
      "stable_path": "/Moved",
      "components": {
        "scene.transform": {
          "translation": [1.0, 2.0, 3.0],
          "rotation_vector": [0.0, 0.0, 0.0],
          "scale": [2.0, 2.0, 2.0]
        }
      }
    }
  ]
})");

            grfx::scene::World world;
            core::Status const status = loadSceneFile(world, path);

            CHECK(core::ok(status));
            auto const entities = world.entities();
            CHECK(entities.size() == 1U);
            if (entities.size() != 1U) {
                return;
            }
            grfx::scene::EntityId const entity = entities.front();
            CHECK(world.component<IdentityComponent>(entity).name == "Moved");
            CHECK(world.component<IdentityComponent>(entity).stable_path == "/Moved");
            CHECK(world.hasComponent<TransformComponent>(entity));
            CHECK(world.component<TransformComponent>(entity).translation == math::Vec3{1.0F, 2.0F, 3.0F});
            CHECK(world.component<TransformComponent>(entity).scale == math::Vec3{2.0F, 2.0F, 2.0F});
        }

        TEST_CASE("loadSceneFile applies scene world settings") {
            std::filesystem::path const path = testFile("delta_grfx_world_settings_scene.scene.json");
            writeText(path, R"({
  "format": "delta-grfx.scene",
  "version": 1,
  "settings": {
    "world": "opengl"
  },
  "entities": []
})");

            grfx::scene::World world;
            core::Status const status = loadSceneFile(world, path);

            CHECK(core::ok(status));
            CHECK(world.settings().world == coordinate::WorldSpaceId::GodotWorld);
            CHECK(world.settings().world_up == math::Vec3{0.0F, 1.0F, 0.0F});
        }

        TEST_CASE("loadSceneFile accepts object entity guid wire form") {
            std::filesystem::path const path = testFile("delta_grfx_object_guid_scene.scene.json");
            writeText(path, R"({
  "format": "delta-grfx.scene",
  "version": 1,
  "entities": [
    {
      "guid": {"high": 12, "low": 34},
      "name": "ObjectGuid",
      "components": {}
    }
  ]
})");

            grfx::scene::World world;
            core::Status const status = loadSceneFile(world, path);

            CHECK(core::ok(status));
            auto const entities = world.entities();
            CHECK(entities.size() == 1U);
            if (entities.size() != 1U) {
                return;
            }
            CHECK(world.component<IdentityComponent>(entities.front()).guid == EntityGuid{.high = 12, .low = 34});
        }

        TEST_CASE("loadSceneFile loads static mesh asset references") {
            std::filesystem::path const path = testFile("delta_grfx_static_mesh_scene.scene.json");
            writeText(path, R"({
  "format": "delta-grfx.scene",
  "version": 1,
  "entities": [
    {
      "guid": "0:11",
      "name": "Mesh",
      "components": {
        "scene.static_mesh": {
          "enabled": true,
          "mesh": "content://models/suzanne.obj",
          "material": "content://materials/default.material"
        }
      }
    }
  ]
})");

            grfx::scene::World world;
            core::Status const status = loadSceneFile(world, path);

            CHECK(core::ok(status));
            auto const entities = world.entities();
            CHECK(entities.size() == 1U);
            if (entities.size() != 1U) {
                return;
            }
            StaticMeshComponent const &mesh = world.component<StaticMeshComponent>(entities.front());
            CHECK(mesh.enabled);
            CHECK(mesh.mesh.canonical_uri == "content://models/suzanne.obj");
            CHECK(mesh.material.canonical_uri == "content://materials/default.material");
        }

        TEST_CASE("loadSceneFile loads hierarchy parent links") {
            std::filesystem::path const path = testFile("delta_grfx_hierarchy_scene.scene.json");
            writeText(path, R"({
  "format": "delta-grfx.scene",
  "version": 1,
  "entities": [
    {"guid": "0:20", "name": "Parent", "components": {}},
    {
      "guid": "0:21",
      "name": "Child",
      "components": {
        "scene.hierarchy": {"parent": "0:20"}
      }
    }
  ]
})");

            grfx::scene::World world;
            core::Status const status = loadSceneFile(world, path);

            CHECK(core::ok(status));
            SceneTreeSnapshot const snapshot = buildSceneTreeSnapshot(world);
            CHECK(snapshot.roots.size() == 1U);
            if (snapshot.roots.size() != 1U) {
                return;
            }
            grfx::scene::EntityId const root = snapshot.roots.front();
            CHECK(snapshot.nodes.at(root).children.size() == 1U);
        }

        TEST_CASE("loadSceneFile rejects missing hierarchy parents") {
            std::filesystem::path const path = testFile("delta_grfx_missing_parent_scene.scene.json");
            writeText(path, R"({
  "format": "delta-grfx.scene",
  "version": 1,
  "entities": [
    {
      "guid": "0:31",
      "name": "Child",
      "components": {
        "scene.hierarchy": {"parent": "0:30"}
      }
    }
  ]
})");

            grfx::scene::World world;
            core::Status const status = loadSceneFile(world, path);

            CHECK_FALSE(core::ok(status));
        }

        TEST_CASE("loadSceneFile rejects unknown components without modifying world") {
            std::filesystem::path const path = testFile("delta_grfx_unknown_component_scene.scene.json");
            writeText(path, R"({
  "format": "delta-grfx.scene",
  "version": 1,
  "entities": [
    {
      "guid": "0:40",
      "name": "Unsupported",
      "components": {
        "scene.unknown": {}
      }
    }
  ]
})");

            grfx::scene::World          world;
            grfx::scene::EntityId const existing = world.createEntity("Existing");

            core::Result<SceneAsset> const asset = readSceneAsset(path);
            CHECK(core::ok(asset));
            if (!core::ok(asset)) {
                return;
            }
            CHECK(asset->entities.size() == 1U);
            if (asset->entities.size() != 1U) {
                return;
            }
            CHECK(asset->entities.front().components.size() == 1U);
            if (asset->entities.front().components.size() != 1U) {
                return;
            }
            CHECK(asset->entities.front().components.front().component_id == "scene.unknown");

            core::Status const status = loadSceneFile(world, path);

            CHECK_FALSE(core::ok(status));
            CHECK(world.isAlive(existing));
            CHECK(world.entities().size() == 1U);
        }

        TEST_CASE("loadSceneFile rejects malformed and unsupported assets") {
            std::filesystem::path const malformed = testFile("delta_grfx_malformed_scene.scene.json");
            writeText(malformed, "{");
            grfx::scene::World world;
            core::Status const malformed_status = loadSceneFile(world, malformed);
            CHECK_FALSE(core::ok(malformed_status));

            std::filesystem::path const unsupported = testFile("delta_grfx_unsupported_scene.scene.json");
            writeText(unsupported, R"({
  "format": "delta-grfx.scene",
  "version": 999,
  "entities": []
})");
            core::Status const unsupported_status = loadSceneFile(world, unsupported);
            CHECK_FALSE(core::ok(unsupported_status));
        }

        TEST_CASE("saveSceneFile writes an empty scene") {
            std::filesystem::path const path = testFile("delta_grfx_saved_empty_scene.scene.json");
            grfx::scene::World          world;

            core::Status const save_status = saveSceneFile(world, path);
            CHECK(core::ok(save_status));

            grfx::scene::World loaded;
            core::Status const load_status = loadSceneFile(loaded, path);
            CHECK(core::ok(load_status));
            CHECK(loaded.entities().empty());
        }

        TEST_CASE("saveSceneFile round-trips transform static mesh and hierarchy") {
            std::filesystem::path const path = testFile("delta_grfx_roundtrip_scene.scene.json");

            grfx::scene::World          world;
            grfx::scene::EntityId const parent = world.createEntity(
                IdentityComponent{
                    .guid        = EntityGuid{.high = 0, .low = 100},
                    .name        = "Parent",
                    .stable_path = "/Parent",
            }
            );
            world.setComponent(
                parent,
                TransformComponent{
                    .translation = {1.0F, 2.0F, 3.0F},
                    .rotation    = math::SO3::identity(),
                    .scale       = {2.0F, 2.0F, 2.0F},
            }
            );

            grfx::scene::EntityId const child = world.createEntity(
                IdentityComponent{
                    .guid        = EntityGuid{.high = 0, .low = 101},
                    .name        = "Child",
                    .stable_path = "/Parent/Child",
            }
            );
            world.setComponent(
                child,
                StaticMeshComponent{
                    .enabled  = true,
                    .mesh     = asset::mesh::assetStaticMeshAssetRef("content://models/suzanne.obj"),
                    .material = asset::material::assetMaterialAssetRef("content://materials/default.material"),
                }
            );
            world.setComponent(child, HierarchyComponent{.parent = parent});

            core::Status const save_status = saveSceneFile(world, path);
            CHECK(core::ok(save_status));

            core::Result<io::json::JsonReader> const saved_json =
                io::json::JsonReader::parseObjectFile(path, "round-trip scene");
            CHECK(core::ok(saved_json));
            if (!core::ok(saved_json)) {
                return;
            }
            io::json::Value const &saved_root = saved_json->value();
            auto const             settings   = saved_root.find("settings");
            CHECK(settings != saved_root.end());
            if (settings != saved_root.end() && settings->is_object()) {
                CHECK(settings->value("world", "") == "default_world");
            }
            auto const entities = saved_root.find("entities");
            CHECK(entities != saved_root.end());
            if (entities == saved_root.end() || !entities->is_array() || entities->empty()) {
                return;
            }
            CHECK((*entities)[0].value("guid", "") == "0:100");

            grfx::scene::World loaded;
            core::Status const load_status = loadSceneFile(loaded, path);
            CHECK(core::ok(load_status));

            SceneTreeSnapshot const snapshot = buildSceneTreeSnapshot(loaded);
            CHECK(snapshot.roots.size() == 1U);
            if (snapshot.roots.size() != 1U) {
                return;
            }

            grfx::scene::EntityId const loaded_parent = snapshot.roots.front();
            CHECK(loaded.component<IdentityComponent>(loaded_parent).name == "Parent");
            CHECK(loaded.component<TransformComponent>(loaded_parent).translation == math::Vec3{1.0F, 2.0F, 3.0F});
            CHECK(snapshot.nodes.at(loaded_parent).children.size() == 1U);
            if (snapshot.nodes.at(loaded_parent).children.size() != 1U) {
                return;
            }

            grfx::scene::EntityId const loaded_child = snapshot.nodes.at(loaded_parent).children.front();
            CHECK(loaded.component<IdentityComponent>(loaded_child).name == "Child");
            CHECK(loaded.hasComponent<StaticMeshComponent>(loaded_child));
            CHECK(loaded.component<StaticMeshComponent>(loaded_child).mesh.canonical_uri == "content://models/suzanne.obj");
            CHECK(
                loaded.component<StaticMeshComponent>(loaded_child).material.canonical_uri ==
                "content://materials/default.material"
            );
        }

        TEST_CASE("captureSceneAsset exposes persistent data without runtime entity handles") {
            grfx::scene::World          world;
            grfx::scene::EntityId const entity = world.createEntity(grfx::scene::IdentityComponent{
                .guid        = grfx::scene::EntityGuid{.high = 1, .low = 200},
                .name        = "Persistent",
                .stable_path = "/Persistent",
            });
            world.setComponent(entity, grfx::scene::TransformComponent{});

            core::Result<SceneAsset> const asset = captureSceneAsset(world);
            CHECK(core::ok(asset));
            if (!core::ok(asset)) {
                return;
            }

            CHECK(asset->entities.size() == 1U);
            if (asset->entities.size() != 1U) {
                return;
            }
            CHECK(asset->entities.front().guid == grfx::scene::EntityGuid{.high = 1, .low = 200});
            CHECK(asset->entities.front().name == "Persistent");
            CHECK(asset->entities.front().components.size() == 1U);
            if (asset->entities.front().components.size() != 1U) {
                return;
            }
            CHECK(asset->entities.front().components.front().component_id == "scene.transform");
        }

    } // namespace
} // namespace delta::grfx::persist::scene
