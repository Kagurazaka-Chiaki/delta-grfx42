#include "command/core/command.hpp"
#include "core/result.hpp"
#include "editor/console/session.hpp"
#include "editor/editor_command_host.hpp"
#include "editor/editor_selection.hpp"
#include "scene/component/hierarchy/component.hpp"
#include "scene/component/identity/component.hpp"
#include "scene/entity.hpp"
#include "scene/hierarchy.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::editor {
    namespace {

        struct EditorConsoleFixture {
            scene::World      world;
            EditorSelection   selection;
            EditorCommandHost command_host;
            scene::EntityId   parent;
            scene::EntityId   child;
            scene::EntityId   other;

            EditorConsoleFixture()
                : parent(world.createEntity(scene::IdentityComponent{
                      .guid        = scene::EntityGuid{.high = 0, .low = 1},
                      .name        = "Parent",
                      .stable_path = "/Parent",
            })),
                child(world.createEntity(scene::IdentityComponent{
                    .guid        = scene::EntityGuid{.high = 0, .low = 2},
                    .name        = "Child",
                    .stable_path = "/Child",
                })),
                other(world.createEntity(scene::IdentityComponent{
                    .guid        = scene::EntityGuid{.high = 0, .low = 3},
                    .name        = "Other",
                    .stable_path = "/Other",
                })) {
                world.setComponent(child, scene::HierarchyComponent{.parent = parent});
            }
        };

        TEST_CASE("EditorConsoleSession prints scene tree") {
            EditorConsoleFixture fixture;
            EditorConsoleSession session;

            EditorConsoleExecutionResult const result =
                session.execute("scene-tree", fixture.world, fixture.selection, fixture.command_host);

            CHECK(result.result.succeeded());
            CHECK(result.result.stdout_lines.size() >= 3U);
            CHECK(result.flags == command::CommandChangeFlags::None);
        }

        TEST_CASE("EditorConsoleSession rejects scene tree file options") {
            EditorConsoleFixture fixture;
            EditorConsoleSession session;

            EditorConsoleExecutionResult const result =
                session.execute("scene-tree --scene abc.json", fixture.world, fixture.selection, fixture.command_host);

            CHECK_FALSE(result.result.succeeded());
            CHECK(result.result.error_category == "schema");
        }

        TEST_CASE("EditorConsoleSession selects entity refs") {
            EditorConsoleFixture fixture;
            EditorConsoleSession session;

            EditorConsoleExecutionResult const result =
                session.execute("select 0:2", fixture.world, fixture.selection, fixture.command_host);

            CHECK(result.result.succeeded());
            CHECK(command::hasFlag(result.flags, command::CommandChangeFlags::Selection));
            CHECK(fixture.selection.entity == fixture.child);
        }

        TEST_CASE("EditorConsoleSession reparents through command host and supports undo") {
            EditorConsoleFixture fixture;
            EditorConsoleSession session;

            EditorConsoleExecutionResult const reparent_result =
                session.execute("reparent 0:2 0:3 --mode keep-local", fixture.world, fixture.selection, fixture.command_host);

            CHECK(reparent_result.result.succeeded());
            CHECK(command::hasFlag(reparent_result.flags, command::CommandChangeFlags::Hierarchy));
            CHECK(scene::parentOf(fixture.world, fixture.child) == fixture.other);

            EditorConsoleExecutionResult const undo_result =
                session.execute("undo", fixture.world, fixture.selection, fixture.command_host);

            CHECK(undo_result.result.succeeded());
            CHECK(command::hasFlag(undo_result.flags, command::CommandChangeFlags::Hierarchy));
            CHECK(scene::parentOf(fixture.world, fixture.child) == fixture.parent);
        }

        TEST_CASE("EditorConsoleSession reparents to root through typed parser") {
            EditorConsoleFixture fixture;
            EditorConsoleSession session;

            EditorConsoleExecutionResult const result =
                session.execute("reparent 0:2 root --mode keep-local", fixture.world, fixture.selection, fixture.command_host);

            CHECK(result.result.succeeded());
            CHECK(command::hasFlag(result.flags, command::CommandChangeFlags::Hierarchy));
            CHECK_FALSE(scene::parentOf(fixture.world, fixture.child).has_value());
        }

        TEST_CASE("EditorConsoleSession rejects invalid reparent mode") {
            EditorConsoleFixture fixture;
            EditorConsoleSession session;

            EditorConsoleExecutionResult const result =
                session.execute("reparent 0:2 root --mode bad", fixture.world, fixture.selection, fixture.command_host);

            CHECK_FALSE(result.result.succeeded());
            CHECK(result.result.error_category == "schema");
            CHECK(scene::parentOf(fixture.world, fixture.child) == fixture.parent);
        }

        TEST_CASE("EditorConsoleSession rejects invalid reparent without changing scene") {
            EditorConsoleFixture fixture;
            EditorConsoleSession session;

            EditorConsoleExecutionResult const result =
                session.execute("reparent 0:2 missing --mode keep-local", fixture.world, fixture.selection, fixture.command_host);

            CHECK_FALSE(result.result.succeeded());
            CHECK(result.flags == command::CommandChangeFlags::None);
            CHECK(scene::parentOf(fixture.world, fixture.child) == fixture.parent);
        }

    } // namespace
} // namespace delta::grfx::editor
