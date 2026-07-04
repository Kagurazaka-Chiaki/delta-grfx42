#include "camera/camera.hpp"
#include "command/core/command.hpp"
#include "command/core/context.hpp"
#include "command/core/history.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <memory>

#include "command_test_helpers.hpp"
#include "feature/builtin.hpp"
#include "feature/camera/commands.hpp"
#include "feature/camera/world_camera.hpp"

namespace delta::grfx::command {
    namespace {

        [[nodiscard]] scene::SceneComponentRegistry const &sceneRegistry() noexcept {
            return feature::builtinFeatureCatalog().sceneComponentRegistry();
        }

        TEST_CASE("set camera command does not create a no-op undo step") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            scene::EntityId const camera_entity = scene::findMainCameraEntity(world);
            camera::Camera const  camera        = scene::camera(world, camera_entity);

            CommandHistory           history;
            CommandChangeFlags const flags =
                history.execute(std::make_unique<SetCameraCommand>(sceneRegistry(), camera_entity, camera, camera), context);

            CHECK(flags == CommandChangeFlags::None);
            CHECK_FALSE(history.canUndo());
            CHECK_FALSE(history.canRedo());
        }

        TEST_CASE("set camera command rejects non camera entity") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            scene::EntityId const entity = world.createEntity("NotCamera");
            camera::Camera        before_camera{};
            camera::Camera        after_camera = before_camera;
            after_camera.setProjection(camera::PerspectiveProjection{
                .vertical_fov_y = camera::PerspectiveProjection{}.vertical_fov_y,
                .aspect_ratio   = camera::PerspectiveProjection{}.aspect_ratio,
                .near_plane     = camera::PerspectiveProjection{}.near_plane,
                .far_plane      = 250.0F,
            });

            CommandHistory history;
            CHECK(
                history.execute(
                    std::make_unique<SetCameraCommand>(sceneRegistry(), entity, before_camera, after_camera),
                    context
                ) ==
                CommandChangeFlags::None
            );
            CHECK_FALSE(history.canUndo());
        }

        TEST_CASE("reset camera command restores camera and selection through undo redo") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            scene::EntityId const camera_entity = scene::findMainCameraEntity(world);
            camera::Camera        before_camera = scene::camera(world, camera_entity);
            before_camera.setPosition({8.0F, 9.0F, 10.0F});
            scene::setCamera(world, camera_entity, before_camera);

            CommandHistory           history;
            CommandChangeFlags const execute_flags =
                history.execute(
                    std::make_unique<ResetCameraCommand>(
                        sceneRegistry(),
                        camera_entity,
                        before_camera,
                        selection,
                        world.settings().world_up
                    ),
                    context
                );

            camera::Camera expected_camera = before_camera;
            expected_camera.setCameraToWorld(scene::defaultCameraToWorld(world));

            CHECK(hasFlag(execute_flags, CommandChangeFlags::Camera));
            CHECK(hasFlag(execute_flags, CommandChangeFlags::Selection));
            CHECK(test::camerasEqual(scene::camera(world, camera_entity), expected_camera));
            CHECK(selection.entity == camera_entity);

            CommandChangeFlags const undo_flags = history.undo(context);
            CHECK(hasFlag(undo_flags, CommandChangeFlags::Camera));
            CHECK(hasFlag(undo_flags, CommandChangeFlags::Selection));
            CHECK(test::camerasEqual(scene::camera(world, camera_entity), before_camera));
            CHECK_FALSE(selection.hasSelection());

            CommandChangeFlags const redo_flags = history.redo(context);
            CHECK(hasFlag(redo_flags, CommandChangeFlags::Camera));
            CHECK(hasFlag(redo_flags, CommandChangeFlags::Selection));
            CHECK(test::camerasEqual(scene::camera(world, camera_entity), expected_camera));
            CHECK(selection.entity == camera_entity);
        }

        TEST_CASE("reset camera command rejects invalid target") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            camera::Camera const before_camera{};

            CommandHistory history;
            CHECK(
                history.execute(
                    std::make_unique<ResetCameraCommand>(
                        sceneRegistry(),
                        scene::EntityId{},
                        before_camera,
                        selection,
                        world.settings().world_up
                    ),
                    context
                ) ==
                CommandChangeFlags::None
            );
            CHECK_FALSE(history.canUndo());
        }

    } // namespace
} // namespace delta::grfx::command
