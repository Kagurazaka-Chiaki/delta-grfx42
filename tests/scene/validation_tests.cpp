#include "asset/mesh/static_mesh_asset.hpp"
#include "scene/query.hpp"
#include "scene/schema.hpp"
#include "scene/validation.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <optional>
#include <string_view>
#include <vector>

#include "feature/builtin.hpp"
#include "feature/camera/world_camera.hpp"
#include "feature/skybox/component.hpp"
#include "feature/static_mesh/preset.hpp"

namespace delta::grfx::scene {
    namespace {

        [[nodiscard]] SceneComponentRegistry const &sceneRegistry() noexcept {
            return feature::builtinFeatureCatalog().sceneComponentRegistry();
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

        TEST_CASE("validation accepts alive entity and rejects invalid or destroyed entities") {
            World world{};
            (void) scene::ensureMainCamera(world);
            EntityId const entity    = world.createEntity("Alive");
            EntityId const destroyed = world.createEntity("Destroyed");
            CHECK(world.destroyEntity(destroyed));

            CHECK(core::ok(validateEntityAlive(world, entity)));
            CHECK_FALSE(core::ok(validateEntityAlive(world, destroyed)));
            CHECK_FALSE(core::ok(validateEntityAlive(world, EntityId{})));
        }

        TEST_CASE("validation reports missing components") {
            World world{};
            (void) scene::ensureMainCamera(world);
            EntityId const entity = world.createEntity("Empty");

            CHECK(core::ok(validateHasComponent(world, entity, sceneRegistry(), SceneComponentKind::Identity)));
            CHECK_FALSE(core::ok(validateHasComponent(world, entity, sceneRegistry(), "scene.camera")));
        }

        TEST_CASE("validation allows editing existing editable components") {
            World world{};
            (void) scene::ensureMainCamera(world);
            EntityId const entity = world.spawn(
                sceneRegistry(),
                scene::staticMeshPreset("Mesh")
                    .staticMesh(asset::mesh::builtinCubeStaticMeshAssetRef())
                    .with(scene::SkyboxComponent{})
                    .build()
            );

            CHECK(core::ok(validateCanEditComponent(world, entity, sceneRegistry(), SceneComponentKind::Transform)));
            CHECK(core::ok(validateCanEditComponent(world, entity, sceneRegistry(), "scene.static_mesh")));
            CHECK(core::ok(validateCanEditComponent(world, entity, sceneRegistry(), "scene.skybox")));
            CHECK_FALSE(core::ok(validateCanEditComponent(world, entity, sceneRegistry(), "scene.camera")));
        }

        TEST_CASE("validation exposes v0 non-removable identity and main camera policy through query") {
            World world{};
            (void) scene::ensureMainCamera(world);
            EntityId const secondary_camera =
                scene::spawnCamera(world, scene::CameraDesc{.name = "Secondary Camera"});

            std::vector<ComponentSummary> const components =
                queryComponents(world, scene::findMainCameraEntity(world), sceneRegistry());
            std::optional<ComponentSummary> const identity = findComponent(components, SceneComponentKind::Identity);
            std::optional<ComponentSummary> const camera   = findComponent(components, "scene.camera");
            std::vector<ComponentSummary> const   secondary_components =
                queryComponents(world, secondary_camera, sceneRegistry());
            std::optional<ComponentSummary> const secondary_camera_component =
                findComponent(secondary_components, "scene.camera");

            CHECK(identity.has_value());
            CHECK(camera.has_value());
            CHECK(secondary_camera_component.has_value());
            if (!identity.has_value() || !camera.has_value() || !secondary_camera_component.has_value()) {
                return;
            }

            CHECK_FALSE(identity->removable);
            CHECK_FALSE(camera->removable);
            CHECK(secondary_camera_component->removable);
        }

    } // namespace
} // namespace delta::grfx::scene
