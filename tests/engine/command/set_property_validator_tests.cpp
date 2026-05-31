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

        TEST_CASE("set property command validator rejects missing camera component") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };
            scene::EntityId const        entity = world.createEntity("NoCameraComponent");
            scene::CameraComponent const before_component{};
            scene::CameraComponent       after_component = before_component;
            after_component.projection                   = camera::OrthographicProjection{};

            CommandHistory history;
            CHECK(
                history.execute(
                    makeErasedSetComponentCommandForSchemaTest(
                        "scene.camera",
                        entity,
                        before_component,
                        after_component
                    ),
                    context
                ) == CommandChangeFlags::None
            );
            CHECK_FALSE(scene::hasCamera(world, entity));
            CHECK_FALSE(history.canUndo());
        }

        TEST_CASE("set property command validator rejects missing identity component") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };
            scene::EntityId const          entity          = world.createEntity("DestroyedIdentity");
            scene::IdentityComponent const before_identity = world.component<delta::grfx::scene::IdentityComponent>(entity);
            scene::IdentityComponent       after_identity  = before_identity;
            after_identity.name                            = "ShouldNotApply";
            CHECK(world.destroyEntity(entity));

            CommandHistory history;
            CHECK(
                history.execute(
                    makeErasedSetComponentCommandForTest(
                        scene::SceneComponentKind::Identity,
                        entity,
                        before_identity,
                        after_identity
                    ),
                    context
                ) == CommandChangeFlags::None
            );
            CHECK_FALSE(history.canUndo());
        }

        TEST_CASE("set property command skips no-op directional light edits") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };
            scene::EntityId const                  entity = world.createEntity("DirectionalLightNoop");
            scene::DirectionalLightComponent const light{
                .enabled   = true,
                .color     = {0.7F, 0.8F, 1.0F},
                .intensity = 2.0F,
            };
            world.setComponent(entity, light);

            CommandHistory history;
            CHECK(
                history.execute(
                    makeErasedSetComponentCommandForSchemaTest(
                        "scene.directional_light",
                        entity,
                        light,
                        light
                    ),
                    context
                ) ==
                CommandChangeFlags::None
            );
            CHECK_FALSE(history.canUndo());
        }

        TEST_CASE("set property command validator rejects missing directional light component") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };
            scene::EntityId const            entity = world.createEntity("NoDirectionalLight");
            scene::DirectionalLightComponent before_light{};
            scene::DirectionalLightComponent after_light{
                .enabled   = true,
                .color     = {1.0F, 0.5F, 0.25F},
                .intensity = 4.0F,
            };

            CommandHistory history;
            CHECK(
                history.execute(
                    makeErasedSetComponentCommandForSchemaTest(
                        "scene.directional_light",
                        entity,
                        before_light,
                        after_light
                    ),
                    context
                ) == CommandChangeFlags::None
            );
            CHECK_FALSE(world.hasComponent<delta::grfx::scene::DirectionalLightComponent>(entity));
            CHECK_FALSE(history.canUndo());
        }

        TEST_CASE("set property command validator prevents execution and undo step") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };
            scene::EntityId const     entity = world.createEntity("NoTransform");
            scene::TransformComponent before_value{};
            scene::TransformComponent after_value{};
            after_value.translation = math::Vec3{7.0F, 8.0F, 9.0F};
            bool setter_called      = false;

            auto command = std::make_unique<SetPropertyCommand<scene::TransformComponent>>(
                PropertyChangeDesc{
                    .path         = {.value = "scene.transform"},
                    .label        = {.value = "Edit Transform"},
                    .change_flags = CommandChangeFlags::Transform,
                },
                before_value,
                after_value,
                [&setter_called](CommandContext &, scene::TransformComponent const &) {
                    setter_called = true;
                },
                [entity](CommandContext const &command_context) {
                    return scene::validateCanEditComponent(
                        command_context.world,
                        entity,
                        sceneRegistry(),
                        scene::SceneComponentKind::Transform
                    );
                }
            );

            CommandHistory history;
            CHECK(history.execute(std::move(command), context) == CommandChangeFlags::None);
            CHECK_FALSE(setter_called);
            CHECK_FALSE(history.canUndo());
        }

        TEST_CASE("set property command validator allows normal undo redo") {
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
            after_transform.translation = math::Vec3{4.0F, 5.0F, 6.0F};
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
                },
                [entity](CommandContext const &command_context) {
                    return scene::validateCanEditComponent(
                        command_context.world,
                        entity,
                        sceneRegistry(),
                        scene::SceneComponentKind::Transform
                    );
                }
            );

            CommandHistory history;
            CHECK(hasFlag(history.execute(std::move(command), context), CommandChangeFlags::Transform));
            CHECK(world.component<delta::grfx::scene::TransformComponent>(entity) == after_transform);
            CHECK(hasFlag(history.undo(context), CommandChangeFlags::Transform));
            CHECK(world.component<delta::grfx::scene::TransformComponent>(entity) == before_transform);
        }

    } // namespace

} // namespace delta::grfx::command
