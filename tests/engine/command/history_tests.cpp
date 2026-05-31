#include "camera/camera.hpp"
#include "command/core/command.hpp"
#include "command/core/context.hpp"
#include "command/core/history.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <cstring>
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

        TEST_CASE("command history starts empty") {
            CommandHistory history;

            CHECK_FALSE(history.canUndo());
            CHECK_FALSE(history.canRedo());
            CHECK(history.undoName().empty());
            CHECK(history.redoName().empty());
        }

        TEST_CASE("command history executes undo and redo") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            scene::EntityId const camera_entity = scene::findMainCameraEntity(world);
            camera::Camera const  before_camera = scene::camera(world, camera_entity);
            camera::Camera        after_camera  = before_camera;
            after_camera.setPosition({2.0F, 3.0F, 4.0F});

            CommandHistory           history;
            CommandChangeFlags const execute_flags = history.execute(
                std::make_unique<SetCameraCommand>(
                    "Move Camera",
                    sceneRegistry(),
                    camera_entity,
                    before_camera,
                    after_camera
                ),
                context
            );

            CHECK(hasFlag(execute_flags, CommandChangeFlags::Camera));
            CHECK(history.canUndo());
            CHECK_FALSE(history.canRedo());
            CHECK(std::strcmp(history.undoName().data(), "Move Camera") == 0);
            CHECK(test::camerasEqual(scene::camera(world, camera_entity), after_camera));

            CommandChangeFlags const undo_flags = history.undo(context);
            CHECK(hasFlag(undo_flags, CommandChangeFlags::Camera));
            CHECK_FALSE(history.canUndo());
            CHECK(history.canRedo());
            CHECK(std::strcmp(history.redoName().data(), "Move Camera") == 0);
            CHECK(test::camerasEqual(scene::camera(world, camera_entity), before_camera));

            CommandChangeFlags const redo_flags = history.redo(context);
            CHECK(hasFlag(redo_flags, CommandChangeFlags::Camera));
            CHECK(history.canUndo());
            CHECK_FALSE(history.canRedo());
            CHECK(test::camerasEqual(scene::camera(world, camera_entity), after_camera));
        }

        TEST_CASE("command history clears redo stack when executing a new command") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            scene::EntityId const camera_entity  = scene::findMainCameraEntity(world);
            camera::Camera const  initial_camera = scene::camera(world, camera_entity);
            camera::Camera        first_camera   = initial_camera;
            first_camera.setPosition({1.0F, 0.0F, 0.0F});
            camera::Camera second_camera = initial_camera;
            second_camera.setPosition({0.0F, 2.0F, 0.0F});

            CommandHistory history;
            (void) history.execute(
                std::make_unique<SetCameraCommand>(
                    "First",
                    sceneRegistry(),
                    camera_entity,
                    initial_camera,
                    first_camera
                ),
                context
            );
            (void) history.undo(context);
            CHECK(history.canRedo());

            (void) history.execute(
                std::make_unique<SetCameraCommand>(
                    "Second",
                    sceneRegistry(),
                    camera_entity,
                    initial_camera,
                    second_camera
                ),
                context
            );
            CHECK(history.canUndo());
            CHECK_FALSE(history.canRedo());
            CHECK(std::strcmp(history.undoName().data(), "Second") == 0);
            CHECK(test::camerasEqual(scene::camera(world, camera_entity), second_camera));
        }

    } // namespace
} // namespace delta::grfx::command
