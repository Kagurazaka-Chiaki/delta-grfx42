#include "asset/asset_id.hpp"
#include "camera/camera.hpp"
#include "camera/projection.hpp"
#include "command/compose/composite.hpp"
#include "command/core/command.hpp"
#include "command/core/context.hpp"
#include "command/core/history.hpp"
#include "command/property/property.hpp"
#include "command/property/schema_set_property.hpp"
#include "command/property/set_property.hpp"
#include "command/scene/component_command_binding.hpp"
#include "command/scene/component_property_command.hpp"
#include "core/type_id.hpp"
#include "math/lie/so3.hpp"
#include "math/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/reflection.hpp"
#include "scene/schema.hpp"
#include "scene/schema_world_adapter.hpp"
#include "scene/validation.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <cstring>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <variant>

#include "feature/builtin.hpp"
#include "feature/camera/component.hpp"
#include "feature/camera/world_camera.hpp"
#include "feature/directional_light/component.hpp"
#include "feature/point_light/component.hpp"
#include "feature/skybox/component.hpp"
#include "feature/static_mesh/component.hpp"
#include "property_command_test_helpers.hpp"
#include "schema/runtime/registry.hpp"
#include "schema/value.hpp"

namespace delta::grfx::command {

    namespace {

        using test::componentCommandBindings;
        using test::makeErasedSetComponentCommandForSchemaTest;
        using test::makeErasedSetComponentCommandForTest;
        using test::sceneRegistry;

        TEST_CASE("set property command executes undo and redo") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            scene::EntityId const camera_entity = scene::findMainCameraEntity(world);
            math::Scalar const    before_near   = camera::nearPlane(scene::camera(world, camera_entity).projection());
            math::Scalar const    after_near    = 0.35F;

            CommandHistory           history;
            CommandChangeFlags const execute_flags = history.execute(
                std::make_unique<SetPropertyCommand<math::Scalar>>(
                    PropertyChangeDesc{
                        .path         = {.value = "scene.camera.near_plane"},
                        .label        = {.value = "Set Camera Near Plane"},
                        .change_flags = CommandChangeFlags::Camera,
                    },
                    before_near,
                    after_near,
                    [camera_entity](CommandContext &command_context, math::Scalar const &value) {
                        camera::Camera     camera     = scene::camera(command_context.world, camera_entity);
                        camera::Projection projection = camera.projection();
                        camera::setNearPlane(projection, value);
                        camera.setProjection(projection);
                        scene::setCamera(command_context.world, camera_entity, camera);
                    }
                ),
                context
            );

            CHECK(hasFlag(execute_flags, CommandChangeFlags::Camera));
            CHECK(camera::nearPlane(scene::camera(world, camera_entity).projection()) == doctest::Approx(after_near));

            CHECK(hasFlag(history.undo(context), CommandChangeFlags::Camera));
            CHECK(camera::nearPlane(scene::camera(world, camera_entity).projection()) == doctest::Approx(before_near));

            CHECK(hasFlag(history.redo(context), CommandChangeFlags::Camera));
            CHECK(camera::nearPlane(scene::camera(world, camera_entity).projection()) == doctest::Approx(after_near));
        }

        TEST_CASE("set property command does not create a no-op undo step") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            scene::EntityId const camera_entity = scene::findMainCameraEntity(world);
            math::Scalar const    near_plane    = camera::nearPlane(scene::camera(world, camera_entity).projection());

            CommandHistory           history;
            CommandChangeFlags const flags = history.execute(
                std::make_unique<SetPropertyCommand<math::Scalar>>(
                    PropertyChangeDesc{
                        .path         = {.value = "scene.camera.near_plane"},
                        .label        = {.value = "Set Camera Near Plane"},
                        .change_flags = CommandChangeFlags::Camera,
                    },
                    near_plane,
                    near_plane,
                    [camera_entity](CommandContext &command_context, math::Scalar const &value) {
                        camera::Camera     camera     = scene::camera(command_context.world, camera_entity);
                        camera::Projection projection = camera.projection();
                        camera::setNearPlane(projection, value);
                        camera.setProjection(projection);
                        scene::setCamera(command_context.world, camera_entity, camera);
                    }
                ),
                context
            );

            CHECK(flags == CommandChangeFlags::None);
            CHECK_FALSE(history.canUndo());
        }

        TEST_CASE("composite property command updates multiple fields as one undo step") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            scene::EntityId const camera_entity = scene::findMainCameraEntity(world);
            math::Scalar const    before_near   = camera::nearPlane(scene::camera(world, camera_entity).projection());
            math::Scalar const    before_far    = camera::farPlane(scene::camera(world, camera_entity).projection());
            math::Scalar const    after_near    = 0.25F;
            math::Scalar const    after_far     = 500.0F;

            auto command = std::make_unique<CompositeCommand>("Edit Camera Lens");
            command->addCommand(
                std::make_unique<SetPropertyCommand<math::Scalar>>(
                    PropertyChangeDesc{
                        .path         = {.value = "scene.camera.near_plane"},
                        .label        = {.value = "Set Camera Near Plane"},
                        .change_flags = CommandChangeFlags::Camera,
                    },
                    before_near,
                    after_near,
                    [camera_entity](CommandContext &command_context, math::Scalar const &value) {
                        camera::Camera     camera     = scene::camera(command_context.world, camera_entity);
                        camera::Projection projection = camera.projection();
                        camera::setNearPlane(projection, value);
                        camera.setProjection(projection);
                        scene::setCamera(command_context.world, camera_entity, camera);
                    }
                )
            );
            command->addCommand(
                std::make_unique<SetPropertyCommand<math::Scalar>>(
                    PropertyChangeDesc{
                        .path         = {.value = "scene.camera.far_plane"},
                        .label        = {.value = "Set Camera Far Plane"},
                        .change_flags = CommandChangeFlags::Camera,
                    },
                    before_far,
                    after_far,
                    [camera_entity](CommandContext &command_context, math::Scalar const &value) {
                        camera::Camera     camera     = scene::camera(command_context.world, camera_entity);
                        camera::Projection projection = camera.projection();
                        camera::setFarPlane(projection, value);
                        camera.setProjection(projection);
                        scene::setCamera(command_context.world, camera_entity, camera);
                    }
                )
            );

            CommandHistory history;
            CHECK(hasFlag(history.execute(std::move(command), context), CommandChangeFlags::Camera));
            CHECK(std::strcmp(history.undoName().data(), "Edit Camera Lens") == 0);
            CHECK(camera::nearPlane(scene::camera(world, camera_entity).projection()) == doctest::Approx(after_near));
            CHECK(camera::farPlane(scene::camera(world, camera_entity).projection()) == doctest::Approx(after_far));

            CHECK(hasFlag(history.undo(context), CommandChangeFlags::Camera));
            CHECK(camera::nearPlane(scene::camera(world, camera_entity).projection()) == doctest::Approx(before_near));
            CHECK(camera::farPlane(scene::camera(world, camera_entity).projection()) == doctest::Approx(before_far));
        }

        TEST_CASE("set property command updates transform component through undo and redo") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };
            scene::EntityId const     entity = world.createEntity("TransformCommand");
            scene::TransformComponent before_transform{};
            scene::TransformComponent after_transform{};
            after_transform.translation = math::Vec3{1.0F, 2.0F, 3.0F};
            after_transform.rotation    = math::SO3::fromAxisAngle(math::Vec3{0.0F, 0.0F, 1.0F}, math::kHalfPi);
            after_transform.scale       = math::Vec3{2.0F, 3.0F, 4.0F};
            world.setComponent(entity, before_transform);

            auto command = std::make_unique<SetPropertyCommand<scene::TransformComponent>>(
                PropertyChangeDesc{
                    .path         = {.value = "scene.transform"},
                    .label        = {.value = "Edit Transform"},
                    .change_flags = CommandChangeFlags::Transform,
                },
                before_transform,
                after_transform,
                [entity](CommandContext &command_context, scene::TransformComponent const &value) {
                    command_context.world.setComponent(entity, value);
                }
            );

            CommandHistory history;
            CHECK(hasFlag(history.execute(std::move(command), context), CommandChangeFlags::Transform));
            CHECK(math::isNearlyEqual(world.component<delta::grfx::scene::TransformComponent>(entity).translation, after_transform.translation));
            CHECK(math::isNearlyEqual(world.component<delta::grfx::scene::TransformComponent>(entity).rotation, after_transform.rotation));
            CHECK(math::isNearlyEqual(world.component<delta::grfx::scene::TransformComponent>(entity).scale, after_transform.scale));

            CHECK(hasFlag(history.undo(context), CommandChangeFlags::Transform));
            CHECK(world.component<delta::grfx::scene::TransformComponent>(entity) == before_transform);

            CHECK(hasFlag(history.redo(context), CommandChangeFlags::Transform));
            CHECK(math::isNearlyEqual(world.component<delta::grfx::scene::TransformComponent>(entity).translation, after_transform.translation));
            CHECK(math::isNearlyEqual(world.component<delta::grfx::scene::TransformComponent>(entity).rotation, after_transform.rotation));
            CHECK(math::isNearlyEqual(world.component<delta::grfx::scene::TransformComponent>(entity).scale, after_transform.scale));
        }

        TEST_CASE("set property command updates static mesh enabled through undo and redo") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };
            scene::EntityId const      entity = world.createEntity("StaticMeshCommand");
            scene::StaticMeshComponent before_static_mesh{};
            scene::StaticMeshComponent after_static_mesh = before_static_mesh;
            after_static_mesh.enabled                    = false;
            world.setComponent(entity, before_static_mesh);

            auto command = std::make_unique<SetPropertyCommand<scene::StaticMeshComponent>>(
                PropertyChangeDesc{
                    .path         = {.value = "scene.static_mesh"},
                    .label        = {.value = "Edit Static Mesh"},
                    .change_flags = CommandChangeFlags::StaticMesh,
                },
                before_static_mesh,
                after_static_mesh,
                [entity](CommandContext &command_context, scene::StaticMeshComponent const &value) {
                    command_context.world.setComponent(entity, value);
                }
            );

            CommandHistory history;
            CHECK(hasFlag(history.execute(std::move(command), context), CommandChangeFlags::StaticMesh));
            CHECK_FALSE(world.component<delta::grfx::scene::StaticMeshComponent>(entity).enabled);

            CHECK(hasFlag(history.undo(context), CommandChangeFlags::StaticMesh));
            CHECK(world.component<delta::grfx::scene::StaticMeshComponent>(entity).enabled);

            CHECK(hasFlag(history.redo(context), CommandChangeFlags::StaticMesh));
            CHECK_FALSE(world.component<delta::grfx::scene::StaticMeshComponent>(entity).enabled);
        }

        TEST_CASE("set property command updates directional light through undo and redo") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };
            scene::EntityId const            entity = world.createEntity("DirectionalLightCommand");
            scene::DirectionalLightComponent before_light{
                .enabled   = true,
                .color     = {1.0F, 1.0F, 1.0F},
                .intensity = 1.0F,
            };
            scene::DirectionalLightComponent after_light{
                .enabled   = false,
                .color     = {0.25F, 0.5F, 1.0F},
                .intensity = 3.0F,
            };
            world.setComponent(entity, before_light);

            CommandHistory history;
            CHECK(hasFlag(
                history.execute(
                    makeErasedSetComponentCommandForSchemaTest(
                        "scene.directional_light",
                        entity,
                        before_light,
                        after_light
                    ),
                    context
                ),
                CommandChangeFlags::DirectionalLight
            ));
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity) == after_light);

            CHECK(hasFlag(history.undo(context), CommandChangeFlags::DirectionalLight));
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity) == before_light);

            CHECK(hasFlag(history.redo(context), CommandChangeFlags::DirectionalLight));
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity) == after_light);
        }

        TEST_CASE("set property command updates identity through undo and redo") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };
            scene::EntityId const          entity          = world.createEntity("IdentityCommand");
            scene::IdentityComponent const before_identity = world.component<delta::grfx::scene::IdentityComponent>(entity);
            scene::IdentityComponent       after_identity  = before_identity;
            after_identity.name                            = "Renamed";
            after_identity.stable_path                     = "scene/renamed";
            PropertyChangeDesc const custom_desc{
                .path         = {.value = "scene.identity"},
                .label        = {.value = "Rename Entity"},
                .change_flags = CommandChangeFlags::Identity,
            };

            CommandHistory           history;
            std::unique_ptr<Command> command = makeErasedSetComponentCommandForTest(
                scene::SceneComponentKind::Identity,
                entity,
                before_identity,
                after_identity,
                &custom_desc
            );
            CHECK(command != nullptr);
            if (command == nullptr) {
                return;
            }
            CHECK(command->name() == "Rename Entity");
            CHECK(hasFlag(
                history.execute(std::move(command), context),
                CommandChangeFlags::Identity
            ));
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(entity) == after_identity);

            CHECK(hasFlag(history.undo(context), CommandChangeFlags::Identity));
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(entity) == before_identity);

            CHECK(hasFlag(history.redo(context), CommandChangeFlags::Identity));
            CHECK(world.component<delta::grfx::scene::IdentityComponent>(entity) == after_identity);
        }

        TEST_CASE("set property command updates camera component projection through undo and redo") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };
            scene::EntityId const entity = world.createEntity("CameraComponentCommand");
            camera::Camera        camera{};
            camera.setProjection(camera::PerspectiveProjection{});
            scene::setCamera(world, entity, camera);

            scene::CameraComponent const before_component = world.component<delta::grfx::scene::CameraComponent>(entity);
            scene::CameraComponent       after_component  = before_component;
            after_component.projection                    = camera::PerspectiveProjection{
                .vertical_fov_y = math::radians(55.0F),
                .aspect_ratio   = 1.0F,
                .near_plane     = 0.05F,
                .far_plane      = 500.0F,
            };

            CommandHistory history;
            CHECK(hasFlag(
                history.execute(
                    makeErasedSetComponentCommandForSchemaTest(
                        "scene.camera",
                        entity,
                        before_component,
                        after_component
                    ),
                    context
                ),
                CommandChangeFlags::Camera
            ));
            CHECK(world.component<delta::grfx::scene::CameraComponent>(entity) == after_component);

            CHECK(hasFlag(history.undo(context), CommandChangeFlags::Camera));
            CHECK(world.component<delta::grfx::scene::CameraComponent>(entity) == before_component);

            CHECK(hasFlag(history.redo(context), CommandChangeFlags::Camera));
            CHECK(world.component<delta::grfx::scene::CameraComponent>(entity) == after_component);
        }

    } // namespace

} // namespace delta::grfx::command
