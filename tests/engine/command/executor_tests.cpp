#include "command/core/command.hpp"
#include "command/scene/executor.hpp"
#include "command/scene/reparent.hpp"
#include "scene/component/hierarchy/component.hpp"
#include "scene/entity.hpp"
#include "scene/hierarchy.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <memory>

namespace delta::grfx::command {
    namespace {

        TEST_CASE("SceneCommandExecutor executes reparent and undo redo") {
            scene::World          world;
            scene::EntityId const parent = world.createEntity("Parent");
            scene::EntityId const child  = world.createEntity("Child");
            SelectionState        selection;
            SceneCommandExecutor  executor;

            SceneCommandOutcome const execute_result = executor.executeCommand(
                world,
                selection,
                std::make_unique<ReparentEntityCommand>(
                    child,
                    parent,
                    scene::ReparentMode::KeepLocal
                )
            );

            CHECK(hasFlag(execute_result.flags, CommandChangeFlags::Hierarchy));
            CHECK(scene::parentOf(world, child) == parent);
            CHECK(executor.canUndo());

            SceneCommandOutcome const undo_result = executor.undo(world, selection);
            CHECK(hasFlag(undo_result.flags, CommandChangeFlags::Hierarchy));
            CHECK_FALSE(scene::parentOf(world, child).has_value());
            CHECK(executor.canRedo());

            SceneCommandOutcome const redo_result = executor.redo(world, selection);
            CHECK(hasFlag(redo_result.flags, CommandChangeFlags::Hierarchy));
            CHECK(scene::parentOf(world, child) == parent);
        }

        TEST_CASE("SceneCommandExecutor skips invalid reparent history") {
            scene::World          world;
            scene::EntityId const child = world.createEntity("Child");
            SelectionState        selection;
            SceneCommandExecutor  executor;

            SceneCommandOutcome const execute_result = executor.executeCommand(
                world,
                selection,
                std::make_unique<ReparentEntityCommand>(
                    child,
                    child,
                    scene::ReparentMode::KeepLocal
                )
            );

            CHECK(execute_result.flags == CommandChangeFlags::None);
            CHECK_FALSE(executor.canUndo());
        }

    } // namespace
} // namespace delta::grfx::command
