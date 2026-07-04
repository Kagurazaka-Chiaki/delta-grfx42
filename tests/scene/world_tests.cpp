#include "asset/material/material_asset.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "math/axis.hpp"
#include "math/lie/so3.hpp"
#include "math/matrix.hpp"
#include "math/matrix/mat_ops.hpp"
#include "math/scalar/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include "coordinate/space.hpp"
#include "feature/camera/world_camera.hpp"
#include "feature/directional_light/component.hpp"
#include "feature/skybox/component.hpp"
#include "feature/static_mesh/component.hpp"

namespace delta::grfx::scene {

    namespace {

        TEST_CASE("World reset starts with no feature-owned camera") {
            World const world{};

            CHECK(world.entities().empty());
            CHECK_FALSE(scene::findMainCameraEntity(world).isValid());
            CHECK(world.settings().world_up == coordinate::defaultWorldUp());
        }

        TEST_CASE("World reset restores default world settings") {
            World world{};
            world.setSettings(WorldSettings{
                .world_up = {0.0F, 1.0F, 0.0F},
            });

            world.reset();

            CHECK(world.settings().world_up == coordinate::defaultWorldUp());
        }

        TEST_CASE("World creates and destroys entity id handles with generation checks") {
            World world{};

            EntityId const entity = world.createEntity();
            CHECK(entity.isValid());
            CHECK(world.isAlive(entity));

            CHECK(world.destroyEntity(entity));
            CHECK_FALSE(world.isAlive(entity));

            EntityId const reused = world.createEntity();
            CHECK(reused.isValid());
            CHECK(world.isAlive(reused));
            CHECK(reused.index == entity.index);
            CHECK(reused.generation != entity.generation);
            CHECK_FALSE(world.isAlive(entity));
            CHECK_FALSE(world.hasComponent<delta::grfx::scene::StaticMeshComponent>(reused));
        }

        TEST_CASE("World entities returns alive entity ids") {
            World world{};

            EntityId const entity = world.createEntity("Transient");
            CHECK(world.destroyEntity(entity));

            for (EntityId const alive_entity: world.entities()) {
                CHECK(world.isAlive(alive_entity));
                CHECK(alive_entity != entity);
            }
        }

        TEST_CASE("World stores transform components") {
            World              world{};
            EntityId const     entity = world.createEntity("TransformOnly");
            TransformComponent transform{};
            transform.translation = math::Vec3{1.0F, 2.0F, 3.0F};
            transform.rotation    = math::SO3::fromAxisAngle(math::Vec3{0.0F, 0.0F, 1.0F}, math::kHalfPi);
            transform.scale       = math::Vec3{2.0F, 3.0F, 4.0F};

            CHECK_FALSE(world.hasComponent<delta::grfx::scene::TransformComponent>(entity));

            world.setComponent(entity, transform);

            CHECK(world.hasComponent<delta::grfx::scene::TransformComponent>(entity));
            CHECK(math::isNearlyEqual(world.component<delta::grfx::scene::TransformComponent>(entity).translation, transform.translation));
            CHECK(math::isNearlyEqual(world.component<delta::grfx::scene::TransformComponent>(entity).rotation, transform.rotation));
            CHECK(math::isNearlyEqual(world.component<delta::grfx::scene::TransformComponent>(entity).scale, transform.scale));
        }

        TEST_CASE("World generic component storage removes one component without clearing others") {
            World          world{};
            EntityId const entity = world.createEntity("Mixed");

            world.setComponent(entity, TransformComponent{});
            world.setComponent(entity, scene::StaticMeshComponent{});

            CHECK(world.hasComponent<delta::grfx::scene::TransformComponent>(entity));
            CHECK(world.hasComponent<delta::grfx::scene::StaticMeshComponent>(entity));
            CHECK(world.removeComponent<scene::StaticMeshComponent>(entity));
            CHECK_FALSE(world.hasComponent<delta::grfx::scene::StaticMeshComponent>(entity));
            CHECK(world.hasComponent<delta::grfx::scene::TransformComponent>(entity));
            CHECK_FALSE(world.removeComponent<scene::StaticMeshComponent>(entity));
        }

        TEST_CASE("World generic component storage reports false for never-created component columns") {
            World          world{};
            EntityId const entity = world.createEntity("Plain");

            CHECK_FALSE(world.hasComponent<delta::grfx::scene::StaticMeshComponent>(entity));
            CHECK_FALSE(world.removeComponent<scene::StaticMeshComponent>(entity));
        }

        TEST_CASE("Transform component builds rigid and scaled local to world transforms") {
            TransformComponent transform{};
            transform.translation = math::Vec3{1.0F, 2.0F, 3.0F};
            transform.rotation    = math::SO3::identity();
            transform.scale       = math::Vec3{2.0F, 3.0F, 4.0F};

            math::Mat4x4 const expected_matrix{
                {2.0F, 0.0F, 0.0F, 1.0F},
                {0.0F, 3.0F, 0.0F, 2.0F},
                {0.0F, 0.0F, 4.0F, 3.0F},
                {0.0F, 0.0F, 0.0F, 1.0F},
            };

            CHECK(math::isNearlyEqual(transform.rigidLocalToWorld().translation(), transform.translation));
            CHECK(math::isNearlyEqual(transform.rigidLocalToWorld().rotation(), transform.rotation));
            CHECK(math::isNearlyEqual(transform.localToWorldMatrix(), expected_matrix));
        }

        TEST_CASE("World stores static mesh components") {
            World                      world{};
            EntityId const             entity = world.createEntity("StaticMesh");
            scene::StaticMeshComponent static_mesh{
                .enabled  = false,
                .mesh     = asset::mesh::builtinCubeStaticMeshAssetRef(),
                .material = asset::material::assetMaterialAssetRef("content://materials/test.material"),
            };

            CHECK_FALSE(world.hasComponent<delta::grfx::scene::StaticMeshComponent>(entity));

            world.setComponent(entity, static_mesh);

            CHECK(world.hasComponent<delta::grfx::scene::StaticMeshComponent>(entity));
            CHECK_FALSE(world.component<delta::grfx::scene::StaticMeshComponent>(entity).enabled);
            CHECK(world.component<delta::grfx::scene::StaticMeshComponent>(entity).mesh == asset::mesh::builtinCubeStaticMeshAssetRef());
            CHECK(world.component<delta::grfx::scene::StaticMeshComponent>(entity).material == asset::material::assetMaterialAssetRef("content://materials/test.material"));
        }

        TEST_CASE("World stores directional light components") {
            World                            world{};
            EntityId const                   entity = world.createEntity("Sun");
            scene::DirectionalLightComponent light{
                .enabled   = false,
                .color     = {1.0F, 0.8F, 0.6F},
                .intensity = 2.5F,
            };

            CHECK_FALSE(world.hasComponent<delta::grfx::scene::DirectionalLightComponent>(entity));

            world.setComponent(entity, light);

            CHECK(world.hasComponent<delta::grfx::scene::DirectionalLightComponent>(entity));
            CHECK_FALSE(world.component<delta::grfx::scene::DirectionalLightComponent>(entity).enabled);
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity).color == math::Vec3{1.0F, 0.8F, 0.6F});
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity).intensity == 2.5F);
        }

        TEST_CASE("World stores skybox components") {
            World                        world{};
            EntityId const               entity = world.createEntity("Skybox");
            scene::SkyboxComponent const skybox{
                .enabled            = false,
                .faces              = scene::defaultSkyboxFaceSet(),
                .environment_map    = {},
                .sky_color          = {0.2F, 0.3F, 0.4F},
                .ground_color       = {0.1F, 0.1F, 0.1F},
                .diffuse_intensity  = 0.75F,
                .specular_intensity = 0.5F,
            };

            CHECK_FALSE(world.hasComponent<delta::grfx::scene::SkyboxComponent>(entity));

            world.setComponent(entity, skybox);

            CHECK(world.hasComponent<delta::grfx::scene::SkyboxComponent>(entity));
            CHECK_FALSE(world.component<delta::grfx::scene::SkyboxComponent>(entity).enabled);
            CHECK(world.component<delta::grfx::scene::SkyboxComponent>(entity).sky_color == math::Vec3{0.2F, 0.3F, 0.4F});
            CHECK(world.component<delta::grfx::scene::SkyboxComponent>(entity).diffuse_intensity == 0.75F);
        }

        TEST_CASE("World clears transform, static mesh, directional light, and skybox components when destroying entity") {
            World          world{};
            EntityId const entity = world.createEntity("Disposable");
            world.setComponent(entity, TransformComponent{});
            world.setComponent(entity, scene::StaticMeshComponent{});
            world.setComponent(entity, scene::DirectionalLightComponent{});
            world.setComponent(entity, scene::SkyboxComponent{});

            CHECK(world.destroyEntity(entity));

            CHECK_FALSE(world.hasComponent<delta::grfx::scene::TransformComponent>(entity));
            CHECK_FALSE(world.hasComponent<delta::grfx::scene::StaticMeshComponent>(entity));
            CHECK_FALSE(world.hasComponent<delta::grfx::scene::DirectionalLightComponent>(entity));
            CHECK_FALSE(world.hasComponent<delta::grfx::scene::SkyboxComponent>(entity));
        }

    } // namespace

} // namespace delta::grfx::scene
