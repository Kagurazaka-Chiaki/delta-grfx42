#include "console/cmd/scene_tree.hpp"

#include "command/text/scene_command_parser.hpp"
#include "core/result.hpp"

#include <string>
#include <vector>

#include "console/adapter/headless/scene.hpp"
#include "console/cmd/command_support.hpp"
#include "console/cmd/scene_support.hpp"
#include "console/core/invocation.hpp"
#include "console/core/result.hpp"
#include "console/core/spec.hpp"

namespace delta::grfx::console {
    namespace {

        [[nodiscard]] CommandReport sceneTreeCommand(CommandInvocation const &invocation) {
            CommandInvocation const                                body_invocation = sceneCommandBodyInvocation(invocation, {"scene"});
            core::Result<command::text::SceneCommandRequest> const request =
                command::text::parseSceneCommand(body_invocation);
            if (!core::ok(request)) {
                return failureReport(2, request.error().message, "schema");
            }

            HeadlessSceneCommandAdapter session;
            CommandReport               load_result = loadHeadlessSession(invocation, session);
            if (!load_result.succeeded()) {
                return load_result;
            }
            return session.execute(*request);
        }

    } // namespace

    void registerSceneTreeCommand(ConsoleKernel &kernel) {
        std::vector<std::string> const scene_tree_options{
            "scene",
        };

        kernel.registerCommand(
            CommandSpec{
                .name                = "scene-tree",
                .aliases             = {},
                .help                = "Print a scene JSON hierarchy without starting the renderer.",
                .allowed_options     = scene_tree_options,
                .min_positional_args = 0,
                .max_positional_args = 0,
            },
            sceneTreeCommand
        );
    }

} // namespace delta::grfx::console
