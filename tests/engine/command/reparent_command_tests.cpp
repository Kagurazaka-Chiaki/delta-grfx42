#include "command/core/context.hpp"
#include "command/core/history.hpp"
#include "command/scene/reparent.hpp"
#include "core/result.hpp"
#include "math/matrix.hpp"
#include "math/scalar.hpp"
#include "scene/component/hierarchy/component.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/hierarchy.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <limits>
#include <memory>
#include <optional>

namespace delta::grfx::command {
    namespace {

        [[nodiscard]] math::Scalar relativeMatrixError(math::Mat4x4 actual, math::Mat4x4 expected) noexcept {
            math::Scalar const denominator =
                math::maximum(math::stableFrobeniusNorm(expected), std::numeric_limits<math::Scalar>::min());
            return math::stableFrobeniusNorm(actual - expected) / denominator;
        }

        [[nodiscard]] scene::TransformComponent transform(math::Vec3 translation) noexcept {
            return scene::TransformComponent{
                .translation = translation,
            };
        }

        TEST_CASE("reparent command executes undo and redo") {
            scene::World          world;
            scene::EntityId const parent = world.createEntity("Parent");
            scene::EntityId const child  = world.createEntity("Child");
            SelectionState        selection;
            CommandContext        context{
                .world     = world,
                .selection = selection,
            };

            CommandHistory           history;
            CommandChangeFlags const execute_flags = history.execute(
                std::make_unique<ReparentEntityCommand>(child, parent, scene::ReparentMode::KeepLocal),
                context
            );

            CHECK(hasFlag(execute_flags, CommandChangeFlags::Hierarchy));
            CHECK(scene::parentOf(world, child) == parent);

            CHECK(hasFlag(history.undo(context), CommandChangeFlags::Hierarchy));
            CHECK_FALSE(scene::parentOf(world, child).has_value());

            CHECK(hasFlag(history.redo(context), CommandChangeFlags::Hierarchy));
            CHECK(scene::parentOf(world, child) == parent);
        }

        TEST_CASE("reparent command does not create no-op undo steps") {
            scene::World          world;
            scene::EntityId const parent = world.createEntity("Parent");
            scene::EntityId const child  = world.createEntity("Child");
            world.setComponent(child, scene::HierarchyComponent{.parent = parent});
            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            CommandHistory           history;
            CommandChangeFlags const flags = history.execute(
                std::make_unique<ReparentEntityCommand>(child, parent, scene::ReparentMode::KeepLocal),
                context
            );

            CHECK(flags == CommandChangeFlags::None);
            CHECK_FALSE(history.canUndo());
        }

        TEST_CASE("reparent command rejects invalid parent changes") {
            scene::World          world;
            scene::EntityId const child = world.createEntity("Child");
            SelectionState        selection;
            CommandContext        context{
                .world     = world,
                .selection = selection,
            };

            CommandHistory           history;
            CommandChangeFlags const flags = history.execute(
                std::make_unique<ReparentEntityCommand>(child, child, scene::ReparentMode::KeepLocal),
                context
            );

            CHECK(flags == CommandChangeFlags::None);
            CHECK_FALSE(history.canUndo());
            CHECK_FALSE(scene::parentOf(world, child).has_value());
        }

        TEST_CASE("keep world reparent command restores hierarchy and transform") {
            scene::World          world;
            scene::EntityId const old_parent = world.createEntity("OldParent");
            scene::EntityId const new_parent = world.createEntity("NewParent");
            scene::EntityId const child      = world.createEntity("Child");
            world.setComponent(old_parent, transform({5.0F, 0.0F, 0.0F}));
            world.setComponent(new_parent, transform({-2.0F, 1.0F, 0.0F}));
            world.setComponent(child, transform({1.0F, 2.0F, 3.0F}));
            world.setComponent(child, scene::HierarchyComponent{.parent = old_parent});

            std::optional<math::Mat4x4> const before_world = scene::localToWorldMatrix(world, child);
            scene::TransformComponent const   before_local = world.component<scene::TransformComponent>(child);
            CHECK(before_world.has_value());
            if (!before_world.has_value()) {
                return;
            }

            SelectionState selection;
            CommandContext context{
                .world     = world,
                .selection = selection,
            };

            CommandHistory           history;
            CommandChangeFlags const execute_flags = history.execute(
                std::make_unique<ReparentEntityCommand>(child, new_parent, scene::ReparentMode::KeepWorld),
                context
            );

            CHECK(hasFlag(execute_flags, CommandChangeFlags::Hierarchy));
            CHECK(hasFlag(execute_flags, CommandChangeFlags::Transform));
            CHECK(scene::parentOf(world, child) == new_parent);
            std::optional<math::Mat4x4> const after_world = scene::localToWorldMatrix(world, child);
            CHECK(after_world.has_value());
            if (after_world.has_value()) {
                CHECK(relativeMatrixError(*after_world, *before_world) < 1.0e-5F);
            }

            CHECK(hasFlag(history.undo(context), CommandChangeFlags::Hierarchy));
            CHECK(scene::parentOf(world, child) == old_parent);
            CHECK(world.component<scene::TransformComponent>(child) == before_local);

            CHECK(hasFlag(history.redo(context), CommandChangeFlags::Hierarchy));
            CHECK(scene::parentOf(world, child) == new_parent);
            std::optional<math::Mat4x4> const redo_world = scene::localToWorldMatrix(world, child);
            CHECK(redo_world.has_value());
            if (redo_world.has_value()) {
                CHECK(relativeMatrixError(*redo_world, *before_world) < 1.0e-5F);
            }
        }

    } // namespace
} // namespace delta::grfx::command
