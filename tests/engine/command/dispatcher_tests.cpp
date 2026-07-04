#include "camera/camera.hpp"
#include "command/core/command.hpp"
#include "command/core/context.hpp"
#include "command/core/dispatcher.hpp"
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

        TEST_CASE("command dispatcher executes commands and exposes undo redo state") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            scene::EntityId const camera_entity    = scene::findMainCameraEntity(world);
            camera::Camera const  before_camera    = scene::camera(world, camera_entity);
            camera::Camera        after_camera     = before_camera;
            camera::Projection    after_projection = after_camera.projection();
            camera::setFarPlane(after_projection, 2500.0F);
            after_camera.setProjection(after_projection);

            CommandDispatcher        dispatcher;
            CommandChangeFlags const execute_flags = dispatcher.executeCommand(
                std::make_unique<SetCameraCommand>(
                    "Set Far Plane",
                    sceneRegistry(),
                    camera_entity,
                    before_camera,
                    after_camera
                ),
                context
            );

            CHECK(hasFlag(execute_flags, CommandChangeFlags::Camera));
            CHECK(dispatcher.canUndo());
            CHECK_FALSE(dispatcher.canRedo());
            CHECK(std::strcmp(dispatcher.undoName().data(), "Set Far Plane") == 0);
            CHECK(test::camerasEqual(scene::camera(world, camera_entity), after_camera));

            CHECK(hasFlag(dispatcher.undo(context), CommandChangeFlags::Camera));
            CHECK_FALSE(dispatcher.canUndo());
            CHECK(dispatcher.canRedo());
            CHECK(test::camerasEqual(scene::camera(world, camera_entity), before_camera));

            CHECK(hasFlag(dispatcher.redo(context), CommandChangeFlags::Camera));
            CHECK(dispatcher.canUndo());
            CHECK_FALSE(dispatcher.canRedo());
            CHECK(test::camerasEqual(scene::camera(world, camera_entity), after_camera));
        }

        TEST_CASE("command dispatcher executes registered actions") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            scene::EntityId const camera_entity    = scene::findMainCameraEntity(world);
            camera::Camera const  before_camera    = scene::camera(world, camera_entity);
            camera::Camera        after_camera     = before_camera;
            camera::Projection    after_projection = after_camera.projection();
            camera::setNearPlane(after_projection, 0.25F);
            after_camera.setProjection(after_projection);

            CommandDispatcher dispatcher;
            CHECK(
                dispatcher.registerAction(
                    {
                        .id           = "camera.test-set-near",
                        .display_name = "Set Test Near",
                        .callback =
                            [&dispatcher, camera_entity, before_camera, after_camera](CommandContext &action_context) {
                                return dispatcher.executeCommand(
                                    std::make_unique<SetCameraCommand>(
                                        "Set Test Near",
                                        sceneRegistry(),
                                        camera_entity,
                                        before_camera,
                                        after_camera
                                    ),
                                    action_context
                                );
                            },
                    }
                )
            );

            CHECK(std::strcmp(dispatcher.actionName("camera.test-set-near").data(), "Set Test Near") == 0);
            CHECK(hasFlag(dispatcher.executeAction("camera.test-set-near", context), CommandChangeFlags::Camera));
            CHECK(dispatcher.canUndo());
            CHECK(test::camerasEqual(scene::camera(world, camera_entity), after_camera));
        }

        TEST_CASE("command dispatcher ignores unknown actions") {
            scene::World world;
            (void) scene::ensureMainCamera(world);
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            CommandDispatcher dispatcher;
            CHECK(dispatcher.executeAction("missing.action", context) == CommandChangeFlags::None);
            CHECK_FALSE(dispatcher.canUndo());
            CHECK_FALSE(dispatcher.canRedo());
        }

    } // namespace
} // namespace delta::grfx::command
