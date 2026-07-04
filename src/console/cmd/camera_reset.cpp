#include "console/cmd/camera_reset.hpp"

#include "command/text/scene_command_parser.hpp"
#include "command/text/scene_command_request.hpp"
#include "core/result.hpp"

#include <string>
#include <variant>
#include <vector>

#include "console/adapter/headless/scene.hpp"
#include "console/cmd/command_support.hpp"
#include "console/cmd/scene_support.hpp"
#include "console/core/invocation.hpp"
#include "console/core/kernel.hpp"
#include "console/core/result.hpp"
#include "console/core/spec.hpp"

namespace delta::grfx::console {
    namespace {

        [[nodiscard]] CommandReport cameraResetCommand(CommandInvocation const &invocation) {
            CommandInvocation const                                body_invocation = sceneCommandBodyInvocation(invocation, {"scene", "output"});
            core::Result<command::text::SceneCommandRequest> const request =
                command::text::parseSceneCommand(body_invocation);
            if (!core::ok(request)) {
                return failureReport(2, request.error().message, "schema");
            }

            command::text::CameraResetRequest const *camera_reset =
                std::get_if<command::text::CameraResetRequest>(&*request);
            if (camera_reset == nullptr || !camera_reset->entity_ref.has_value()) {
                return failureReport(2, "camera-reset requires a camera entity ref.", "schema");
            }

            std::string const *output_path = optionValue(invocation, "output");
            if (output_path == nullptr || output_path->empty()) {
                return failureReport(2, "--output is required for mutation commands.", "schema");
            }

            HeadlessSceneCommandAdapter session;
            CommandReport               load_result = loadHeadlessSession(invocation, session);
            if (!load_result.succeeded()) {
                return load_result;
            }

            CommandReport result = session.execute(*request);
            if (!result.succeeded()) {
                return result;
            }

            core::Status const save_status = session.saveScene(*output_path);
            if (!core::ok(save_status)) {
                return failureReport(1, "Scene save failed: " + save_status.error().message, "io");
            }

            result.stdout_lines.push_back("scene output: " + *output_path);
            result.artifacts["scene"] = *output_path;
            return result;
        }

    } // namespace

    void registerCameraResetCommand(ConsoleKernel &kernel) {
        std::vector<std::string> const options{
            "scene",
            "output",
        };

        kernel.registerCommand(
            CommandSpec{
                .name                = "camera-reset",
                .aliases             = {"scene.camera.reset"},
                .help                = "Reset a camera in a scene JSON and write the result to --output.",
                .allowed_options     = options,
                .min_positional_args = 0,
                .max_positional_args = 1,
            },
            cameraResetCommand
        );
    }

} // namespace delta::grfx::console
