#include "command/core/command.hpp"
#include "command/core/context.hpp"
#include "command/core/history.hpp"
#include "command/property/property.hpp"
#include "command/scene/component_command_binding.hpp"
#include "core/type_id.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <memory>

#include "feature/camera/world_camera.hpp"
#include "feature/skybox/component.hpp"
#include "property_command_test_helpers.hpp"

namespace delta::grfx::command {

    namespace {

        using test::componentCommandBindings;
        using test::sceneRegistry;

        TEST_CASE("scene component command bindings map kernel component kinds to command flags") {
            CHECK(componentCommandBindings().size() == 9U);
            CHECK(
                sceneComponentCommandChangeFlags(componentCommandBindings(), scene::SceneComponentKind::Identity) ==
                CommandChangeFlags::Identity
            );
            CHECK(
                sceneComponentCommandChangeFlags(componentCommandBindings(), scene::SceneComponentKind::Transform) ==
                CommandChangeFlags::Transform
            );
            CHECK(
                sceneComponentCommandChangeFlags(componentCommandBindings(), scene::SceneComponentKind::Hierarchy) ==
                CommandChangeFlags::Hierarchy
            );
        }

        TEST_CASE("scene component command bindings map schema ids to command flags") {
            CHECK(
                sceneComponentCommandChangeFlagsForSchemaId(componentCommandBindings(), sceneRegistry(), "scene.identity") ==
                CommandChangeFlags::Identity
            );
            CHECK(
                sceneComponentCommandChangeFlagsForSchemaId(componentCommandBindings(), sceneRegistry(), "scene.transform") ==
                CommandChangeFlags::Transform
            );
            CHECK(
                sceneComponentCommandChangeFlagsForSchemaId(componentCommandBindings(), sceneRegistry(), "scene.hierarchy") ==
                CommandChangeFlags::Hierarchy
            );
            CHECK(
                sceneComponentCommandChangeFlagsForSchemaId(componentCommandBindings(), sceneRegistry(), "scene.camera") ==
                CommandChangeFlags::Camera
            );
            CHECK(
                sceneComponentCommandChangeFlagsForSchemaId(componentCommandBindings(), sceneRegistry(), "scene.static_mesh") ==
                CommandChangeFlags::StaticMesh
            );
            CHECK(
                sceneComponentCommandChangeFlagsForSchemaId(componentCommandBindings(), sceneRegistry(), "scene.model") ==
                CommandChangeFlags::StaticMesh
            );
            CHECK(
                sceneComponentCommandChangeFlagsForSchemaId(componentCommandBindings(), sceneRegistry(), "scene.directional_light") ==
                CommandChangeFlags::DirectionalLight
            );
            CHECK(
                sceneComponentCommandChangeFlagsForSchemaId(componentCommandBindings(), sceneRegistry(), "scene.point_light") ==
                CommandChangeFlags::SceneComponent
            );
            CHECK(
                sceneComponentCommandChangeFlagsForSchemaId(componentCommandBindings(), sceneRegistry(), "scene.skybox") ==
                CommandChangeFlags::Skybox
            );
            CHECK(
                sceneComponentCommandChangeFlagsForSchemaId(componentCommandBindings(), sceneRegistry(), "scene.unknown") ==
                CommandChangeFlags::None
            );
        }

        TEST_CASE("scene component command bindings keep component type and default label metadata") {
            SceneComponentCommandBindingDesc const *skybox =
                sceneComponentCommandBindingForSchemaId(componentCommandBindings(), sceneRegistry(), "scene.skybox");
            CHECK(skybox != nullptr);
            if (skybox == nullptr) {
                return;
            }

            CHECK(skybox->component_type == core::typeId<scene::SkyboxComponent>());
            CHECK(skybox->set_component.default_label == "Edit Skybox");
            CHECK(skybox->set_component.create != nullptr);
        }

        TEST_CASE("scene component command binding creates erased set component commands") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };
            scene::EntityId const entity = world.createEntity("SkyboxCommandBinding");

            scene::SkyboxComponent before_skybox{};
            scene::SkyboxComponent after_skybox = before_skybox;
            after_skybox.diffuse_intensity      = 0.125F;
            world.setComponent(entity, before_skybox);

            std::unique_ptr<Command> command = makeErasedSetSceneComponentCommandForSchemaId(
                sceneRegistry(),
                componentCommandBindings(),
                "scene.skybox",
                entity,
                &before_skybox,
                &after_skybox
            );

            CHECK(command != nullptr);
            if (command == nullptr) {
                return;
            }
            CommandHistory history;
            CHECK(hasFlag(history.execute(std::move(command), context), CommandChangeFlags::Skybox));
            CHECK(world.component<scene::SkyboxComponent>(entity).diffuse_intensity == doctest::Approx(0.125F));
            CHECK(hasFlag(history.undo(context), CommandChangeFlags::Skybox));
            CHECK(
                world.component<scene::SkyboxComponent>(entity).diffuse_intensity ==
                doctest::Approx(before_skybox.diffuse_intensity)
            );
        }

        TEST_CASE("scene component command binding rejects invalid erased command payloads") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            scene::EntityId const     entity = world.createEntity("InvalidErasedCommandPayload");
            scene::TransformComponent transform{};

            CHECK(
                makeErasedSetSceneComponentCommand(
                    sceneRegistry(),
                    componentCommandBindings(),
                    scene::SceneComponentKind::Transform,
                    entity,
                    nullptr,
                    &transform
                ) == nullptr
            );
            CHECK(
                makeErasedSetSceneComponentCommand(
                    sceneRegistry(),
                    componentCommandBindings(),
                    scene::SceneComponentKind::Transform,
                    entity,
                    &transform,
                    nullptr
                ) == nullptr
            );
        }

        TEST_CASE("scene component property change desc uses schema ids and impact flags") {
            PropertyChangeDesc const static_mesh =
                sceneComponentCommandChangeDescForSchemaId(sceneRegistry(), componentCommandBindings(), "scene.static_mesh", "Edit Static Mesh");
            CHECK(static_mesh.path.value == "scene.static_mesh");
            CHECK(static_mesh.label.value == "Edit Static Mesh");
            CHECK(static_mesh.change_flags == CommandChangeFlags::StaticMesh);

            PropertyChangeDesc const point_light =
                sceneComponentCommandChangeDescForSchemaId(sceneRegistry(), componentCommandBindings(), "scene.point_light", "Edit Point Light");
            CHECK(point_light.path.value == "scene.point_light");
            CHECK(point_light.label.value == "Edit Point Light");
            CHECK(point_light.change_flags == CommandChangeFlags::SceneComponent);

            PropertyChangeDesc const skybox =
                sceneComponentCommandChangeDescForSchemaId(sceneRegistry(), componentCommandBindings(), "scene.skybox", "Edit Skybox");
            CHECK(skybox.path.value == "scene.skybox");
            CHECK(skybox.label.value == "Edit Skybox");
            CHECK(skybox.change_flags == CommandChangeFlags::Skybox);
        }

    } // namespace

} // namespace delta::grfx::command
