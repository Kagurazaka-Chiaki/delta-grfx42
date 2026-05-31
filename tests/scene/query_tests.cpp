#include "asset/mesh/static_mesh_asset.hpp"
#include "core/type_id.hpp"
#include "scene/query.hpp"
#include "scene/schema.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <optional>
#include <string_view>
#include <vector>

#include "feature/builtin.hpp"
#include "feature/camera/component.hpp"
#include "feature/camera/world_camera.hpp"
#include "feature/directional_light/preset.hpp"
#include "feature/point_light/preset.hpp"
#include "feature/skybox/preset.hpp"
#include "feature/static_mesh/preset.hpp"

namespace delta::grfx::scene {
    namespace {
        [[nodiscard]] SceneComponentRegistry const &sceneRegistry() noexcept {
            return feature::builtinFeatureCatalog().sceneComponentRegistry();
        }

        [[nodiscard]] bool containsComponent(
            std::vector<ComponentSummary> const &components,
            SceneComponentKind                   kind
        ) {
            for (ComponentSummary const &component: components) {
                if (component.kind == kind) {
                    return true;
                }
            }
            return false;
        }

        [[nodiscard]] bool containsComponent(
            std::vector<ComponentSummary> const &components,
            std::string_view                     schema_id
        ) {
            for (ComponentSummary const &component: components) {
                if (component.schema_id == schema_id) {
                    return true;
                }
            }
            return false;
        }

        [[nodiscard]] std::optional<ComponentSummary> findComponent(
            std::vector<ComponentSummary> const &components,
            SceneComponentKind                   kind
        ) {
            for (ComponentSummary const &component: components) {
                if (component.kind == kind) {
                    return component;
                }
            }
            return std::nullopt;
        }

        [[nodiscard]] std::optional<ComponentSummary> findComponent(
            std::vector<ComponentSummary> const &components,
            std::string_view                     schema_id
        ) {
            for (ComponentSummary const &component: components) {
                if (component.schema_id == schema_id) {
                    return component;
                }
            }
            return std::nullopt;
        }

        TEST_CASE("query entities returns default main camera summary") {
            World world{};
            (void) scene::ensureMainCamera(world);

            std::vector<EntitySummary> const entities = queryEntities(world);

            CHECK(entities.size() == 1U);
            if (entities.empty()) {
                return;
            }

            CHECK(entities.front().entity == scene::findMainCameraEntity(world));
            CHECK(entities.front().guid.isValid());
            CHECK(entities.front().display_name == "Camera");
            CHECK(entities.front().alive);
        }

        TEST_CASE("query entity reports spawned entity preset identity") {
            World world{};
            (void) scene::ensureMainCamera(world);
            EntityId const entity = world.spawn(
                sceneRegistry(),
                scene::staticMeshPreset("MeshEntity")
                    .staticMesh(asset::mesh::builtinCubeStaticMeshAssetRef())
                    .build()
            );

            std::optional<EntitySummary> const summary = queryEntity(world, entity);

            CHECK(summary.has_value());
            if (!summary.has_value()) {
                return;
            }

            CHECK(summary->entity == entity);
            CHECK(summary->display_name == "MeshEntity");
            CHECK(summary->guid.isValid());
            CHECK(summary->alive);
        }

        TEST_CASE("query components reports camera static mesh light and skybox kinds") {
            World world{};
            (void) scene::ensureMainCamera(world);
            EntityId const camera_entity = scene::findMainCameraEntity(world);
            EntityId const mesh_entity   = world.spawn(
                sceneRegistry(),
                scene::staticMeshPreset("Mesh")
                    .staticMesh(asset::mesh::builtinCubeStaticMeshAssetRef())
                    .build()
            );
            EntityId const light_entity       = world.spawn(sceneRegistry(), scene::directionalLightPreset("Sun").build());
            EntityId const point_light_entity = world.spawn(sceneRegistry(), scene::pointLightPreset("Lamp").build());
            EntityId const skybox_entity      = world.spawn(sceneRegistry(), scene::skyboxPreset().build());

            std::vector<ComponentSummary> const camera_components =
                queryComponents(world, camera_entity, sceneRegistry());
            std::vector<ComponentSummary> const mesh_components =
                queryComponents(world, mesh_entity, sceneRegistry());
            std::vector<ComponentSummary> const light_components =
                queryComponents(world, light_entity, sceneRegistry());
            std::vector<ComponentSummary> const point_light_components =
                queryComponents(world, point_light_entity, sceneRegistry());
            std::vector<ComponentSummary> const skybox_components =
                queryComponents(world, skybox_entity, sceneRegistry());

            CHECK(containsComponent(camera_components, SceneComponentKind::Identity));
            CHECK(containsComponent(camera_components, SceneComponentKind::Transform));
            CHECK(containsComponent(camera_components, "scene.camera"));

            CHECK(containsComponent(mesh_components, SceneComponentKind::Identity));
            CHECK(containsComponent(mesh_components, SceneComponentKind::Transform));
            CHECK(containsComponent(mesh_components, "scene.static_mesh"));

            CHECK(containsComponent(light_components, SceneComponentKind::Identity));
            CHECK(containsComponent(light_components, SceneComponentKind::Transform));
            CHECK(containsComponent(light_components, "scene.directional_light"));

            CHECK(containsComponent(point_light_components, SceneComponentKind::Identity));
            CHECK(containsComponent(point_light_components, SceneComponentKind::Transform));
            CHECK(containsComponent(point_light_components, "scene.point_light"));

            CHECK(containsComponent(skybox_components, SceneComponentKind::Identity));
            CHECK(containsComponent(skybox_components, SceneComponentKind::Transform));
            CHECK(containsComponent(skybox_components, "scene.skybox"));
        }

        TEST_CASE("query skips destroyed entities and invalid entity summaries") {
            World world{};
            (void) scene::ensureMainCamera(world);
            EntityId const entity = world.createEntity("Transient");
            CHECK(world.destroyEntity(entity));

            std::vector<EntitySummary> const   entities = queryEntities(world);
            std::optional<EntitySummary> const summary  = queryEntity(world, entity);

            CHECK_FALSE(summary.has_value());
            for (EntitySummary const &alive_entity: entities) {
                CHECK(alive_entity.entity != entity);
            }
        }

        TEST_CASE("query component summaries expose type and removable policy") {
            World world{};
            (void) scene::ensureMainCamera(world);

            std::vector<ComponentSummary> const components =
                queryComponents(world, scene::findMainCameraEntity(world), sceneRegistry());
            std::optional<ComponentSummary> const identity = findComponent(components, SceneComponentKind::Identity);
            std::optional<ComponentSummary> const camera   = findComponent(components, "scene.camera");

            CHECK(identity.has_value());
            CHECK(camera.has_value());
            if (!identity.has_value() || !camera.has_value()) {
                return;
            }

            CHECK(identity->type_id == core::typeId<IdentityComponent>());
            CHECK(camera->type_id == core::typeId<scene::CameraComponent>());
            CHECK_FALSE(identity->removable);
            CHECK_FALSE(camera->removable);
        }

    } // namespace
} // namespace delta::grfx::scene
