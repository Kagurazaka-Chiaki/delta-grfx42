#include "command/core/command.hpp"
#include "command/text/scene_command_request.hpp"
#include "core/result.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>

#include "headless/scene_session.hpp"

namespace delta::grfx::headless {
    namespace {

        [[nodiscard]] std::filesystem::path writeHeadlessScene(std::string const &name) {
            std::filesystem::path const path = std::filesystem::temp_directory_path() / name;
            std::ofstream               output{path};
            output
                << R"json({
  "format": "delta-grfx.scene",
  "version": 1,
  "entities": [
    {"guid": "0:1", "name": "Parent", "stable_path": "/Parent", "components": {}},
    {
      "guid": "0:2",
      "name": "Child",
      "stable_path": "/Child",
      "components": {"scene.hierarchy": {"parent": "0:1"}}
    },
    {"guid": "0:3", "name": "Other", "stable_path": "/Other", "components": {}}
  ]
})json";
            return path;
        }

        TEST_CASE("SceneCommandSession returns neutral scene tree result") {
            SceneCommandSession session;
            core::Status const  load_status = session.loadScene(writeHeadlessScene("delta_grfx_headless_session_tree.scene.json"));
            CHECK(core::ok(load_status));
            if (!core::ok(load_status)) {
                return;
            }

            HeadlessCommandResult const result = session.sceneTree();

            CHECK(result.succeeded());
            CHECK(result.stdout_lines.size() >= 3U);
            CHECK(result.flags == command::CommandChangeFlags::None);
        }

        TEST_CASE("SceneCommandSession selects and reparents entities") {
            SceneCommandSession session;
            core::Status const  load_status = session.loadScene(writeHeadlessScene("delta_grfx_headless_session_reparent.scene.json"));
            CHECK(core::ok(load_status));
            if (!core::ok(load_status)) {
                return;
            }

            HeadlessCommandResult const select_result = session.select("0:2");
            CHECK(select_result.succeeded());
            CHECK(command::hasFlag(select_result.flags, command::CommandChangeFlags::Selection));

            HeadlessCommandResult const reparent_result =
                session.reparent("0:2", "0:3", scene::ReparentMode::KeepLocal);
            CHECK(reparent_result.succeeded());
            CHECK(command::hasFlag(reparent_result.flags, command::CommandChangeFlags::Hierarchy));
            CHECK(reparent_result.dirty);
            CHECK(session.dirty());
        }

        TEST_CASE("SceneCommandSession dirty tracks unsaved world changes") {
            SceneCommandSession session;
            core::Status const  load_status = session.loadScene(writeHeadlessScene("delta_grfx_headless_session_dirty.scene.json"));
            CHECK(core::ok(load_status));
            if (!core::ok(load_status)) {
                return;
            }
            CHECK_FALSE(session.dirty());

            HeadlessCommandResult const empty_undo = session.execute(command::text::UndoRequest{});
            CHECK(empty_undo.succeeded());
            CHECK_FALSE(session.dirty());

            HeadlessCommandResult const reparent_result = session.execute(command::text::ReparentRequest{
                .child_ref  = "0:2",
                .parent_ref = "0:3",
                .mode       = scene::ReparentMode::KeepLocal,
            });
            CHECK(reparent_result.succeeded());
            CHECK(session.dirty());

            std::filesystem::path const output_path =
                std::filesystem::temp_directory_path() / "delta_grfx_headless_session_dirty_output.scene.json";
            core::Status const save_status = session.saveScene(output_path);
            CHECK(core::ok(save_status));
            if (!core::ok(save_status)) {
                return;
            }
            CHECK_FALSE(session.dirty());

            HeadlessCommandResult const undo_result = session.execute(command::text::UndoRequest{});
            CHECK(undo_result.succeeded());
            CHECK(command::hasFlag(undo_result.flags, command::CommandChangeFlags::Hierarchy));
            CHECK(session.dirty());
        }

        TEST_CASE("SceneCommandSession executes typed scene command requests") {
            SceneCommandSession session;
            core::Status const  load_status = session.loadScene(writeHeadlessScene("delta_grfx_headless_session_execute.scene.json"));
            CHECK(core::ok(load_status));
            if (!core::ok(load_status)) {
                return;
            }

            HeadlessCommandResult const tree_result = session.execute(command::text::SceneTreeRequest{});
            CHECK(tree_result.succeeded());
            CHECK(tree_result.stdout_lines.size() >= 3U);

            HeadlessCommandResult const reparent_result = session.execute(command::text::ReparentRequest{
                .child_ref  = "0:2",
                .parent_ref = "root",
                .mode       = scene::ReparentMode::KeepLocal,
            });
            CHECK(reparent_result.succeeded());
            CHECK(command::hasFlag(reparent_result.flags, command::CommandChangeFlags::Hierarchy));
            CHECK(session.dirty());
        }

        TEST_CASE("SceneCommandSession reports invalid entity refs as status errors") {
            SceneCommandSession session;
            core::Status const  load_status = session.loadScene(writeHeadlessScene("delta_grfx_headless_session_invalid.scene.json"));
            CHECK(core::ok(load_status));
            if (!core::ok(load_status)) {
                return;
            }

            HeadlessCommandResult const result = session.select("missing");

            CHECK_FALSE(result.succeeded());
            CHECK_FALSE(core::ok(result.status));
        }

    } // namespace
} // namespace delta::grfx::headless
