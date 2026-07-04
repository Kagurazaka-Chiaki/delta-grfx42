#include "console/cmd/app_run.hpp"

#include "core/result.hpp"
#include "engine/application.hpp"

#include <cstdlib>
#include <string>
#include <vector>

#include "console/cmd/app_context.hpp"
#include "console/cmd/command_support.hpp"
#include "console/core/invocation.hpp"
#include "console/core/result.hpp"
#include "console/core/spec.hpp"

namespace delta::grfx::console {
    namespace {

        [[nodiscard]] CommandReport runApplication(AppCommandOptions const &options, bool enable_editor) {
            Application app{buildAppConfig(options, enable_editor)};

            core::Status status = app.initialize();
            if (!core::ok(status)) {
                return failureReport(1, "startup failed: " + status.error().message, "runtime");
            }

            status = populateConfiguredScene(app, options);
            if (!core::ok(status)) {
                return failureReport(1, status.error().message, "runtime");
            }

            status = app.run();
            if (!core::ok(status)) {
                return failureReport(1, "runtime failed: " + status.error().message, "runtime");
            }

            return {
                .exit_code      = app.exitCode(),
                .stdout_lines   = {},
                .stderr_lines   = {},
                .artifacts      = {},
                .error_category = app.exitCode() == EXIT_SUCCESS ? "ok" : "runtime",
            };
        }

        [[nodiscard]] CommandReport editorCommand(CommandInvocation const &invocation) {
            AppCommandOptions options;
            CommandReport     parse_result = parseAppOptions(invocation, options, false);
            if (!parse_result.succeeded()) {
                return parse_result;
            }
            return runApplication(options, true);
        }

        [[nodiscard]] CommandReport runtimeCommand(CommandInvocation const &invocation) {
            AppCommandOptions options;
            CommandReport     parse_result = parseAppOptions(invocation, options, false);
            if (!parse_result.succeeded()) {
                return parse_result;
            }
            return runApplication(options, false);
        }

    } // namespace

    void registerAppRunCommands(ConsoleKernel &kernel) {
        std::vector<std::string> const editor_options{
            "width",
            "height",
            "shader-toolchain",
            "asset",
            "scene",
        };
        std::vector<std::string> const runtime_options{
            "width",
            "height",
            "present",
            "shader-toolchain",
            "asset",
            "scene",
            "overlays",
        };

        kernel.registerCommand(
            CommandSpec{
                .name                = "editor",
                .aliases             = {},
                .help                = "Start the editor demo.",
                .allowed_options     = editor_options,
                .min_positional_args = 0,
                .max_positional_args = 0,
            },
            editorCommand
        );
        kernel.registerCommand(
            CommandSpec{
                .name                = "runtime",
                .aliases             = {},
                .help                = "Start editorless runtime mode.",
                .allowed_options     = runtime_options,
                .min_positional_args = 0,
                .max_positional_args = 0,
            },
            runtimeCommand
        );
    }

} // namespace delta::grfx::console
