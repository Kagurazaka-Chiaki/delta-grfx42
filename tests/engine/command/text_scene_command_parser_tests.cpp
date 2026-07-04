#include "command/text/scene_command_parser.hpp"
#include "core/result.hpp"

#include <doctest/doctest.h>

#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace delta::grfx::command::text {
    namespace {

        [[nodiscard]] console::CommandInvocation invocation(
            std::string                                  name,
            std::vector<std::string>                     positional = {},
            std::unordered_map<std::string, std::string> options    = {}
        ) {
            return console::CommandInvocation{
                .raw_line        = name,
                .command_name    = std::move(name),
                .positional_args = std::move(positional),
                .options         = std::move(options),
                .source          = console::CommandSource::Unknown,
            };
        }

        TEST_CASE("scene command parser parses scene tree") {
            core::Result<SceneCommandRequest> const request = parseSceneCommand(invocation("scene-tree"));

            CHECK(core::ok(request));
            if (!core::ok(request)) {
                return;
            }
            CHECK(std::holds_alternative<SceneTreeRequest>(*request));
        }

        TEST_CASE("scene command parser parses select") {
            core::Result<SceneCommandRequest> const request = parseSceneCommand(invocation("select", {"0:2"}));

            CHECK(core::ok(request));
            if (!core::ok(request)) {
                return;
            }

            SelectRequest const *select = std::get_if<SelectRequest>(&*request);
            CHECK(select != nullptr);
            if (select == nullptr) {
                return;
            }
            CHECK(select->entity_ref == "0:2");
        }

        TEST_CASE("scene command parser parses reparent with default keep world mode") {
            core::Result<SceneCommandRequest> const request = parseSceneCommand(invocation("reparent", {"0:2", "root"}));

            CHECK(core::ok(request));
            if (!core::ok(request)) {
                return;
            }

            ReparentRequest const *reparent = std::get_if<ReparentRequest>(&*request);
            CHECK(reparent != nullptr);
            if (reparent == nullptr) {
                return;
            }
            CHECK(reparent->child_ref == "0:2");
            CHECK(reparent->parent_ref == "root");
            CHECK(reparent->mode == scene::ReparentMode::KeepWorld);
        }

        TEST_CASE("scene command parser parses reparent mode option") {
            core::Result<SceneCommandRequest> const request =
                parseSceneCommand(invocation("reparent", {
                                                             "0:2", "0:1"
            },
                                             {{"mode", "keep-local"}}));

            CHECK(core::ok(request));
            if (!core::ok(request)) {
                return;
            }

            ReparentRequest const *reparent = std::get_if<ReparentRequest>(&*request);
            CHECK(reparent != nullptr);
            if (reparent == nullptr) {
                return;
            }
            CHECK(reparent->child_ref == "0:2");
            CHECK(reparent->parent_ref == "0:1");
            CHECK(reparent->mode == scene::ReparentMode::KeepLocal);
        }

        TEST_CASE("scene command parser parses camera reset") {
            core::Result<SceneCommandRequest> const no_ref_request = parseSceneCommand(invocation("camera-reset"));

            CHECK(core::ok(no_ref_request));
            if (!core::ok(no_ref_request)) {
                return;
            }
            CameraResetRequest const *no_ref = std::get_if<CameraResetRequest>(&*no_ref_request);
            CHECK(no_ref != nullptr);
            if (no_ref == nullptr) {
                return;
            }
            CHECK_FALSE(no_ref->entity_ref.has_value());

            core::Result<SceneCommandRequest> const explicit_ref_request =
                parseSceneCommand(invocation("camera-reset", {"0:1"}));
            CHECK(core::ok(explicit_ref_request));
            if (!core::ok(explicit_ref_request)) {
                return;
            }
            CameraResetRequest const *explicit_ref = std::get_if<CameraResetRequest>(&*explicit_ref_request);
            CHECK(explicit_ref != nullptr);
            if (explicit_ref == nullptr) {
                return;
            }
            CHECK(explicit_ref->entity_ref == "0:1");

            core::Result<SceneCommandRequest> const alias_request =
                parseSceneCommand(invocation("scene.camera.reset", {"0:1"}));
            CHECK(core::ok(alias_request));
            if (!core::ok(alias_request)) {
                return;
            }
            CameraResetRequest const *alias = std::get_if<CameraResetRequest>(&*alias_request);
            CHECK(alias != nullptr);
            if (alias == nullptr) {
                return;
            }
            CHECK(alias->entity_ref == "0:1");
        }

        TEST_CASE("scene command parser rejects invalid command shapes") {
            CHECK_FALSE(core::ok(parseSceneCommand(invocation("unknown"))));
            CHECK_FALSE(core::ok(parseSceneCommand(invocation("select"))));
            CHECK_FALSE(core::ok(parseSceneCommand(invocation("select", {"0:1", "0:2"}))));
            CHECK_FALSE(core::ok(parseSceneCommand(invocation("reparent", {"0:2"}))));
            CHECK_FALSE(core::ok(parseSceneCommand(invocation("reparent", {"0:2", "0:1", "0:3"}))));
            CHECK_FALSE(core::ok(parseSceneCommand(invocation("camera-reset", {"0:1", "0:2"}))));
            CHECK_FALSE(core::ok(parseSceneCommand(invocation("reparent", {
                                                                              "0:2", "0:1"
            },
                                                              {{"mode", "bad"}}))));
            CHECK_FALSE(core::ok(parseSceneCommand(invocation("reparent", {
            },
                                                              {{"child", "0:2"}, {"parent", "root"}}))));
        }

        TEST_CASE("scene command parser rejects cli only file options") {
            CHECK_FALSE(core::ok(parseSceneCommand(invocation("scene-tree", {
            },
                                                              {{"scene", "scene.json"}}))));
            CHECK_FALSE(core::ok(parseSceneCommand(invocation("reparent", {
                                                                              "0:2", "root"
            },
                                                              {{"output", "out.json"}}))));
            CHECK_FALSE(core::ok(parseSceneCommand(invocation("camera-reset", {
            },
                                                              {{"output", "out.json"}}))));
        }

    } // namespace
} // namespace delta::grfx::command::text
