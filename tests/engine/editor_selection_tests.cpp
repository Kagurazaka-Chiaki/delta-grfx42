#include "camera/camera.hpp"
#include "command/core/command.hpp"
#include "editor/editor_command_host.hpp"
#include "editor/editor_selection.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"
#include "scene/component/hierarchy/component.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/hierarchy.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <string>

#include "feature/camera/world_camera.hpp"

namespace delta::grfx::editor {
    namespace {

        TEST_CASE("editor selection validation clears destroyed entities") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            scene::EntityId entity = world.createEntity("Selected");
            EditorSelection selection{
                .entity = entity,
            };

            CHECK(validateSelection(selection, world));

            CHECK(world.destroyEntity(entity));
            CHECK_FALSE(validateSelection(selection, world));
            CHECK_FALSE(selection.hasSelection());
        }

        TEST_CASE("entity display name uses identity name with stable fallback") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            scene::EntityId named_entity   = world.createEntity("Named");
            scene::EntityId unnamed_entity = world.createEntity();

            CHECK(entityDisplayName(world, named_entity) == "Named");
            CHECK(entityDisplayName(world, unnamed_entity) == "Entity " + std::to_string(unnamed_entity.index) + ":" + std::to_string(unnamed_entity.generation));
        }

        TEST_CASE("editor command host clears stale selection before actions") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            scene::EntityId entity = world.createEntity("Selected");
            EditorSelection selection{
                .entity = entity,
            };
            EditorCommandHost command_host;

            CHECK(world.destroyEntity(entity));

            command::CommandChangeFlags const flags = command_host.executeAction(world, selection, "edit.undo");

            CHECK(flags == command::CommandChangeFlags::None);
            CHECK_FALSE(selection.hasSelection());
        }

        TEST_CASE("editor command host routes schema camera reset action to selected entity") {
            scene::World world;
            (void) scene::ensureMainCamera(world);

            scene::EntityId const camera_entity = world.createEntity("SelectedCamera");
            camera::Camera        camera{};
            scene::setCamera(world, camera_entity, camera);
            camera.setPosition(math::Vec3{3.0F, 4.0F, 5.0F});
            scene::setCamera(world, camera_entity, camera);
            camera::Camera expected_reset_camera = camera;
            expected_reset_camera.setCameraToWorld(scene::defaultCameraToWorld(world));

            EditorSelection selection{
                .entity = camera_entity,
            };
            EditorCommandHost command_host;

            command::CommandChangeFlags const flags =
                command_host.executeAction(world, selection, "scene.camera.reset");

            CHECK(command::hasFlag(flags, command::CommandChangeFlags::Camera));
            CHECK(command::hasFlag(flags, command::CommandChangeFlags::Selection));
            CHECK(selection.entity == camera_entity);
            CHECK(math::isNearlyEqual(scene::camera(world, camera_entity).position(), expected_reset_camera.position()));

            CHECK(command_host.canUndo());
            CHECK(command::hasFlag(command_host.executeAction(world, selection, "edit.undo"), command::CommandChangeFlags::Camera));
            CHECK(math::isNearlyEqual(scene::camera(world, camera_entity).position(), math::Vec3{3.0F, 4.0F, 5.0F}));

            CHECK(command::hasFlag(command_host.executeAction(world, selection, "edit.redo"), command::CommandChangeFlags::Camera));
            CHECK(math::isNearlyEqual(scene::camera(world, camera_entity).position(), expected_reset_camera.position()));
        }

        TEST_CASE("editor command host ignores schema camera reset without camera selection") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            scene::EntityId entity = world.createEntity("NotCamera");
            EditorSelection selection{
                .entity = entity,
            };
            EditorCommandHost command_host;

            CHECK(
                command_host.executeAction(world, selection, "scene.camera.reset") ==
                command::CommandChangeFlags::None
            );
            CHECK_FALSE(command_host.canUndo());
        }

        TEST_CASE("editor command host reset camera pose preserves current selection") {
            scene::World          world;
            scene::EntityId const camera_entity = scene::ensureMainCamera(world);
            camera::Camera        camera        = scene::camera(world, camera_entity);
            camera.setPosition(math::Vec3{3.0F, 4.0F, 5.0F});
            scene::setCamera(world, camera_entity, camera);
            camera::Camera expected_reset_camera = camera;
            expected_reset_camera.setCameraToWorld(scene::defaultCameraToWorld(world));

            scene::EntityId const selected_entity = world.createEntity("SelectedMesh");
            EditorSelection       selection{
                .entity = selected_entity,
            };
            EditorCommandHost command_host;

            command::CommandChangeFlags const flags =
                command_host.resetCameraPose(world, selection, camera_entity);

            CHECK(command::hasFlag(flags, command::CommandChangeFlags::Camera));
            CHECK_FALSE(command::hasFlag(flags, command::CommandChangeFlags::Selection));
            CHECK(selection.entity == selected_entity);
            CHECK(math::isNearlyEqual(scene::camera(world, camera_entity).position(), expected_reset_camera.position()));
        }

        TEST_CASE("editor command host executes reparent commands through history") {
            scene::World          world;
            scene::EntityId const parent = world.createEntity("Parent");
            scene::EntityId const child  = world.createEntity("Child");
            EditorSelection       selection{
                .entity = child,
            };
            EditorCommandHost command_host;

            command::CommandChangeFlags const flags =
                command_host.reparentEntity(world, selection, child, parent);

            CHECK(command::hasFlag(flags, command::CommandChangeFlags::Hierarchy));
            CHECK(scene::parentOf(world, child) == parent);
            CHECK(command_host.canUndo());

            command::CommandChangeFlags const undo_flags =
                command_host.executeAction(world, selection, "edit.undo");
            CHECK(command::hasFlag(undo_flags, command::CommandChangeFlags::Hierarchy));
            CHECK_FALSE(scene::parentOf(world, child).has_value());

            command::CommandChangeFlags const redo_flags =
                command_host.executeAction(world, selection, "edit.redo");
            CHECK(command::hasFlag(redo_flags, command::CommandChangeFlags::Hierarchy));
            CHECK(scene::parentOf(world, child) == parent);
        }

        TEST_CASE("editor command host rejects invalid reparent commands without history") {
            scene::World          world;
            scene::EntityId const entity = world.createEntity("Entity");
            EditorSelection       selection{
                .entity = entity,
            };
            EditorCommandHost command_host;

            command::CommandChangeFlags const flags =
                command_host.reparentEntity(world, selection, entity, entity);

            CHECK(flags == command::CommandChangeFlags::None);
            CHECK_FALSE(command_host.canUndo());
            CHECK_FALSE(scene::parentOf(world, entity).has_value());
        }

        TEST_CASE("editor command host keep world reparent reports transform changes") {
            scene::World          world;
            scene::EntityId const old_parent = world.createEntity("OldParent");
            scene::EntityId const new_parent = world.createEntity("NewParent");
            scene::EntityId const child      = world.createEntity("Child");

            world.setComponent(
                old_parent,
                scene::TransformComponent{
                    .translation = {5.0F, 0.0F, 0.0F},
            }
            );
            world.setComponent(
                new_parent,
                scene::TransformComponent{
                    .translation = {-2.0F, 1.0F, 0.0F},
            }
            );
            world.setComponent(
                child,
                scene::TransformComponent{
                    .translation = {1.0F, 2.0F, 3.0F},
            }
            );
            world.setComponent(child, scene::HierarchyComponent{.parent = old_parent});

            EditorSelection selection{
                .entity = child,
            };
            EditorCommandHost command_host;

            command::CommandChangeFlags const flags =
                command_host.reparentEntity(world, selection, child, new_parent);

            CHECK(command::hasFlag(flags, command::CommandChangeFlags::Hierarchy));
            CHECK(command::hasFlag(flags, command::CommandChangeFlags::Transform));
            CHECK(scene::parentOf(world, child) == new_parent);
        }

    } // namespace
} // namespace delta::grfx::editor
