#include "asset/material/material_asset.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "math/matrix.hpp"
#include "math/matrix/mat_ops.hpp"
#include "math/vector.hpp"
#include "render/item/static_mesh_item.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <vector>

#include "feature/static_mesh/component.hpp"
#include "feature/static_mesh/render_extract.hpp"

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] scene::EntityId spawnStaticMeshEntity(scene::World &world) {
            scene::EntityId const entity = world.createEntity("StaticMesh");
            world.setComponent(entity, scene::TransformComponent{});
            world.setComponent(entity, scene::StaticMeshComponent{});
            return entity;
        }

        TEST_CASE("static mesh extraction returns spawned static mesh asset item") {
            scene::World          world{};
            scene::EntityId const static_mesh_entity = spawnStaticMeshEntity(world);
            (void) static_mesh_entity;

            std::vector<StaticMeshRenderItem> const items = extractStaticMeshRenderItems(world);

            CHECK(items.size() == 1U);
            if (items.empty()) {
                return;
            }
            CHECK(items.front().mesh == asset::mesh::builtinCubeStaticMeshAssetRef());
            CHECK(items.front().material == asset::material::builtinDefaultMaterialAssetRef());
            CHECK(items.front().local_to_world == math::Mat4x4::identity());
        }

        TEST_CASE("static mesh extraction uses entity transform") {
            scene::World              world{};
            scene::EntityId const     static_mesh_entity = spawnStaticMeshEntity(world);
            scene::TransformComponent transform{};
            transform.translation = math::Vec3{1.0F, 2.0F, 3.0F};
            transform.scale       = math::Vec3{2.0F, 3.0F, 4.0F};
            world.setComponent(static_mesh_entity, transform);

            std::vector<StaticMeshRenderItem> const items = extractStaticMeshRenderItems(world);

            CHECK(items.size() == 1U);
            if (items.empty()) {
                return;
            }
            CHECK(math::isNearlyEqual(items.front().local_to_world, transform.localToWorldMatrix()));
        }

        TEST_CASE("static mesh extraction skips disabled static meshes") {
            scene::World               world{};
            scene::EntityId const      static_mesh_entity = spawnStaticMeshEntity(world);
            scene::StaticMeshComponent static_mesh        = world.component<delta::grfx::scene::StaticMeshComponent>(static_mesh_entity);
            static_mesh.enabled                           = false;
            world.setComponent(static_mesh_entity, static_mesh);

            std::vector<StaticMeshRenderItem> const items = extractStaticMeshRenderItems(world);

            CHECK(items.empty());
        }

        TEST_CASE("static mesh extraction skips static meshes without transforms") {
            scene::World          world{};
            scene::EntityId const static_mesh_only = world.createEntity("StaticMeshOnly");
            world.setComponent(static_mesh_only, scene::StaticMeshComponent{});

            std::vector<StaticMeshRenderItem> const items = extractStaticMeshRenderItems(world);

            CHECK(items.empty());
        }

        TEST_CASE("static mesh extraction skips destroyed static mesh entities") {
            scene::World          world{};
            scene::EntityId const static_mesh_entity = spawnStaticMeshEntity(world);
            CHECK(world.destroyEntity(static_mesh_entity));

            std::vector<StaticMeshRenderItem> const items = extractStaticMeshRenderItems(world);

            CHECK(items.empty());
        }

        TEST_CASE("static mesh extraction carries material asset ref") {
            scene::World                     world{};
            scene::StaticMeshComponent const static_mesh{
                .enabled  = true,
                .mesh     = asset::mesh::builtinCubeStaticMeshAssetRef(),
                .material = asset::material::assetMaterialAssetRef("content://materials/test.material"),
            };
            scene::EntityId const entity = world.createEntity("StaticMesh");
            world.setComponent(entity, scene::TransformComponent{});
            world.setComponent(entity, static_mesh);

            std::vector<StaticMeshRenderItem> const items = extractStaticMeshRenderItems(world);

            CHECK(items.size() == 1U);
            if (items.empty()) {
                return;
            }
            CHECK(items.front().material == static_mesh.material);
        }

        TEST_CASE("static mesh extraction carries material slot overrides") {
            scene::World               world{};
            scene::StaticMeshComponent static_mesh{
                .enabled = true,
                .mesh    = asset::mesh::builtinCubeStaticMeshAssetRef(),
            };
            static_mesh.material_overrides.push_back(scene::StaticMeshMaterialOverride{
                .slot_index = 2U,
                .material   = asset::material::assetMaterialAssetRef("content://materials/slot_2.material"),
            });
            scene::EntityId const entity = world.createEntity("StaticMesh");
            world.setComponent(entity, scene::TransformComponent{});
            world.setComponent(entity, static_mesh);

            std::vector<StaticMeshRenderItem> const items = extractStaticMeshRenderItems(world);

            CHECK(items.size() == 1U);
            if (items.empty()) {
                return;
            }
            CHECK(items.front().material_overrides == static_mesh.material_overrides);
        }

    } // namespace
} // namespace delta::grfx::render
