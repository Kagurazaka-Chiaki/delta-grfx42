#include "command/core/command.hpp"
#include "command/text/scene_command_request.hpp"
#include "core/result.hpp"
#include "scene/entity_ref.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>

#include "feature/camera/world_camera.hpp"
#include "headless/scene_session.hpp"
#include "persist/scene/scene_file.hpp"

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

        [[nodiscard]] std::filesystem::path writeHeadlessCameraScene(std::string const &name) {
            std::filesystem::path const path = std::filesystem::temp_directory_path() / name;
            std::ofstream               output{path};
            output
                << R"json({
  "format": "delta-grfx.scene",
  "version": 1,
  "entities": [
    {
      "guid": "0:1",
      "name": "Camera",
      "stable_path": "/Camera",
      "components": {
        "scene.transform": {"translation": [7.0, 8.0, 9.0]},
        "scene.camera": {"main": true}
      }
    },
    {"guid": "0:2", "name": "NotCamera", "stable_path": "/NotCamera", "components": {}}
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

            HeadlessCommandReport const result = session.sceneTree();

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

            HeadlessCommandReport const select_result = session.select("0:2");
            CHECK(select_result.succeeded());
            CHECK(command::hasFlag(select_result.flags, command::CommandChangeFlags::Selection));

            HeadlessCommandReport const reparent_result =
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

            HeadlessCommandReport const empty_undo = session.execute(command::text::UndoRequest{});
            CHECK(empty_undo.succeeded());
            CHECK_FALSE(session.dirty());

            HeadlessCommandReport const reparent_result = session.execute(command::text::ReparentRequest{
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

            HeadlessCommandReport const undo_result = session.execute(command::text::UndoRequest{});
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

            HeadlessCommandReport const tree_result = session.execute(command::text::SceneTreeRequest{});
            CHECK(tree_result.succeeded());
            CHECK(tree_result.stdout_lines.size() >= 3U);

            HeadlessCommandReport const reparent_result = session.execute(command::text::ReparentRequest{
                .child_ref  = "0:2",
                .parent_ref = "root",
                .mode       = scene::ReparentMode::KeepLocal,
            });
            CHECK(reparent_result.succeeded());
            CHECK(command::hasFlag(reparent_result.flags, command::CommandChangeFlags::Hierarchy));
            CHECK(session.dirty());
        }

        TEST_CASE("SceneCommandSession resets explicit camera through typed request") {
            SceneCommandSession session;
            core::Status const  load_status =
                session.loadScene(writeHeadlessCameraScene("delta_grfx_headless_session_camera_reset.scene.json"));
            CHECK(core::ok(load_status));
            if (!core::ok(load_status)) {
                return;
            }

            HeadlessCommandReport const reset_result = session.execute(command::text::CameraResetRequest{
                .entity_ref = "0:1",
            });
            CHECK(reset_result.succeeded());
            CHECK(command::hasFlag(reset_result.flags, command::CommandChangeFlags::Camera));
            CHECK(command::hasFlag(reset_result.flags, command::CommandChangeFlags::Selection));
            CHECK(reset_result.dirty);
            CHECK(session.dirty());

            std::filesystem::path const output_path =
                std::filesystem::temp_directory_path() / "delta_grfx_headless_session_camera_reset_output.scene.json";
            core::Status const save_status = session.saveScene(output_path);
            CHECK(core::ok(save_status));
            if (!core::ok(save_status)) {
                return;
            }

            scene::World       output_world;
            core::Status const reload_status = persist::scene::loadSceneFile(output_world, output_path);
            CHECK(core::ok(reload_status));
            if (!core::ok(reload_status)) {
                return;
            }

            core::Result<scene::EntityId> const camera_entity = scene::resolveEntityRef(output_world, "0:1");
            CHECK(core::ok(camera_entity));
            if (!core::ok(camera_entity) || !scene::hasCamera(output_world, *camera_entity)) {
                return;
            }
            CHECK(math::isNearlyEqual(scene::camera(output_world, *camera_entity).cameraToWorld(), scene::defaultCameraToWorld(output_world)));

            HeadlessCommandReport const undo_result = session.execute(command::text::UndoRequest{});
            CHECK(undo_result.succeeded());
            CHECK(command::hasFlag(undo_result.flags, command::CommandChangeFlags::Camera));
        }

        TEST_CASE("SceneCommandSession rejects invalid camera reset targets") {
            SceneCommandSession session;
            core::Status const  load_status =
                session.loadScene(writeHeadlessCameraScene("delta_grfx_headless_session_camera_reset_invalid.scene.json"));
            CHECK(core::ok(load_status));
            if (!core::ok(load_status)) {
                return;
            }

            HeadlessCommandReport const missing_ref = session.execute(command::text::CameraResetRequest{});
            CHECK_FALSE(missing_ref.succeeded());
            CHECK_FALSE(session.dirty());

            HeadlessCommandReport const non_camera = session.execute(command::text::CameraResetRequest{
                .entity_ref = "0:2",
            });
            CHECK_FALSE(non_camera.succeeded());
            CHECK_FALSE(session.dirty());
        }

        TEST_CASE("SceneCommandSession reports invalid entity refs as status errors") {
            SceneCommandSession session;
            core::Status const  load_status = session.loadScene(writeHeadlessScene("delta_grfx_headless_session_invalid.scene.json"));
            CHECK(core::ok(load_status));
            if (!core::ok(load_status)) {
                return;
            }

            HeadlessCommandReport const result = session.select("missing");

            CHECK_FALSE(result.succeeded());
            CHECK_FALSE(core::ok(result.status));
        }

    } // namespace
} // namespace delta::grfx::headless
