#include "asset/material/material_asset.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/entity_preset.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include "coordinate/space.hpp"
#include "feature/builtin.hpp"
#include "feature/camera/world_camera.hpp"
#include "feature/directional_light/component.hpp"
#include "feature/directional_light/preset.hpp"
#include "feature/point_light/preset.hpp"
#include "feature/skybox/preset.hpp"
#include "feature/static_mesh/preset.hpp"

namespace delta::grfx::scene {

    namespace {

        [[nodiscard]] SceneComponentRegistry const &sceneRegistry() noexcept {
            return feature::builtinFeatureCatalog().sceneComponentRegistry();
        }

        TEST_CASE("World spawns entity preset with transform, mesh component, and material") {
            World              world{};
            TransformComponent transform{};
            transform.translation = math::Vec3{1.0F, 2.0F, 3.0F};
            transform.scale       = math::Vec3{2.0F, 3.0F, 4.0F};

            scene::StaticMeshComponent static_mesh{
                .enabled  = true,
                .mesh     = asset::mesh::assetStaticMeshAssetRef("content://models/private.obj"),
                .material = asset::material::assetMaterialAssetRef("content://materials/private.material"),
            };

            EntityId const entity = world.spawn(
                sceneRegistry(),
                entityPreset("Configured Mesh").transform(transform).with(static_mesh)
            );

            CHECK(entity.isValid());
            CHECK(world.hasComponent<delta::grfx::scene::IdentityComponent>(entity));
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(entity).name == "Configured Mesh");
            CHECK(world.hasComponent<delta::grfx::scene::TransformComponent>(entity));
            CHECK(world.hasComponent<delta::grfx::scene::StaticMeshComponent>(entity));
            CHECK(math::isNearlyEqual(world.component<delta::grfx::scene::TransformComponent>(entity).translation, transform.translation));
            CHECK(math::isNearlyEqual(world.component<delta::grfx::scene::TransformComponent>(entity).scale, transform.scale));
            CHECK(world.component<delta::grfx::scene::StaticMeshComponent>(entity).mesh == static_mesh.mesh);
            CHECK(world.component<delta::grfx::scene::StaticMeshComponent>(entity).material == static_mesh.material);
        }

        TEST_CASE("World spawns entity preset builder mesh and material") {
            World world{};

            EntityId const entity = world.spawn(
                sceneRegistry(),
                scene::staticMeshPreset("Builder Mesh")
                    .staticMesh(
                        "content://models/private.obj",
                        coordinate::WorldSpaceId::DefaultWorld,
                        coordinate::WorldSpaceId::DefaultWorld
                    )
                    .material("content://materials/private.material")
                    .build()
            );

            CHECK(entity.isValid());
            CHECK(world.hasComponent<delta::grfx::scene::StaticMeshComponent>(entity));
            CHECK(world.component<delta::grfx::scene::StaticMeshComponent>(entity).mesh.canonical_uri == "content://models/private.obj");
            CHECK(world.component<delta::grfx::scene::StaticMeshComponent>(entity).mesh.source_space == coordinate::WorldSpaceId::DefaultWorld);
            CHECK(world.component<delta::grfx::scene::StaticMeshComponent>(entity).mesh.target_space == coordinate::WorldSpaceId::DefaultWorld);
            CHECK(world.component<delta::grfx::scene::StaticMeshComponent>(entity).material == asset::material::assetMaterialAssetRef("content://materials/private.material"));
        }

        TEST_CASE("Entity preset builder material creates default mesh component") {
            World world{};

            EntityId const entity =
                world.spawn(
                    sceneRegistry(),
                    scene::staticMeshPreset("MaterialOnly").material("content://materials/private.material").build()
                );

            CHECK(entity.isValid());
            CHECK(world.hasComponent<delta::grfx::scene::StaticMeshComponent>(entity));
            CHECK(asset::mesh::isBuiltinStaticMeshAsset(world.component<delta::grfx::scene::StaticMeshComponent>(entity).mesh, asset::mesh::BuiltinStaticMeshAssetKind::Cube));
            CHECK(world.component<delta::grfx::scene::StaticMeshComponent>(entity).material == asset::material::assetMaterialAssetRef("content://materials/private.material"));
        }

        TEST_CASE("World spawns entity preset builder directional light through generic with") {
            World                                  world{};
            scene::DirectionalLightComponent const light{
                .enabled   = false,
                .color     = {1.0F, 0.8F, 0.6F},
                .intensity = 2.5F,
            };

            EntityId const entity = world.spawn(sceneRegistry(), entityPreset("Sun").with(light));

            CHECK(entity.isValid());
            CHECK(world.hasComponent<delta::grfx::scene::TransformComponent>(entity));
            CHECK(world.hasComponent<delta::grfx::scene::DirectionalLightComponent>(entity));
            CHECK_FALSE(world.hasComponent<delta::grfx::scene::StaticMeshComponent>(entity));
            CHECK_FALSE(world.component<delta::grfx::scene::DirectionalLightComponent>(entity).enabled);
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity).color == light.color);
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity).intensity == light.intensity);
        }

        TEST_CASE("World spawns directional light preset") {
            World world{};

            EntityId const entity = world.spawn(
                sceneRegistry(),
                scene::directionalLightPreset("Sun")
                    .color({1.0F, 0.95F, 0.85F})
                    .intensity(1.5F)
                    .build()
            );

            CHECK(entity.isValid());
            CHECK(world.hasComponent<delta::grfx::scene::TransformComponent>(entity));
            CHECK(world.hasComponent<delta::grfx::scene::DirectionalLightComponent>(entity));
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity).color == math::Vec3{1.0F, 0.95F, 0.85F});
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity).intensity == 1.5F);
        }

        TEST_CASE("World spawns point light preset") {
            World world{};

            EntityId const entity = world.spawn(
                sceneRegistry(),
                scene::pointLightPreset("Fill Light")
                    .position({1.0F, 2.0F, 3.0F})
                    .color({0.4F, 0.6F, 1.0F})
                    .intensity(3.0F)
                    .range(8.0F)
                    .build()
            );

            CHECK(entity.isValid());
            CHECK(world.hasComponent<delta::grfx::scene::TransformComponent>(entity));
            CHECK(world.hasComponent<delta::grfx::scene::PointLightComponent>(entity));
            CHECK(world.component<delta::grfx::scene::TransformComponent>(entity).translation == math::Vec3{1.0F, 2.0F, 3.0F});
            CHECK(world.component<delta::grfx::scene::PointLightComponent>(entity).color == math::Vec3{0.4F, 0.6F, 1.0F});
            CHECK(world.component<delta::grfx::scene::PointLightComponent>(entity).intensity == 3.0F);
            CHECK(world.component<delta::grfx::scene::PointLightComponent>(entity).range == 8.0F);
        }

        TEST_CASE("World spawns skybox preset") {
            World world{};

            EntityId const entity = world.spawn(sceneRegistry(), scene::skyboxPreset().build());

            CHECK(entity.isValid());
            CHECK(world.hasComponent<delta::grfx::scene::IdentityComponent>(entity));
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(entity).name == "Skybox");
            CHECK(world.hasComponent<delta::grfx::scene::TransformComponent>(entity));
            CHECK(world.hasComponent<delta::grfx::scene::SkyboxComponent>(entity));
            CHECK_FALSE(world.hasComponent<delta::grfx::scene::StaticMeshComponent>(entity));
            CHECK(world.component<delta::grfx::scene::SkyboxComponent>(entity).faces.right.canonical_uri == "content://skybox/sky_right.jpg");
        }

        TEST_CASE("World spawns entity preset without implicit static mesh") {
            World world{};

            EntityId const entity = world.spawn(sceneRegistry(), entityPreset("EmptyEntity").build());

            CHECK(entity.isValid());
            CHECK(world.hasComponent<delta::grfx::scene::IdentityComponent>(entity));
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(entity).name == "EmptyEntity");
            CHECK_FALSE(world.hasComponent<delta::grfx::scene::StaticMeshComponent>(entity));
        }

    } // namespace

} // namespace delta::grfx::scene
