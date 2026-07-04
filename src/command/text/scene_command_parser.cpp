#include "command/text/scene_command_parser.hpp"

#include "core/result.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace delta::grfx::command::text {
    namespace {

        [[nodiscard]] std::string const *optionValue(
            console::CommandInvocation const &invocation,
            std::string_view                  name
        ) {
            auto const found = invocation.options.find(std::string{name});
            if (found == invocation.options.end()) {
                return nullptr;
            }
            return &found->second;
        }

        [[nodiscard]] bool hasOption(console::CommandInvocation const &invocation, std::string_view name) {
            return optionValue(invocation, name) != nullptr;
        }

        [[nodiscard]] core::Result<SceneCommandRequest> rejectUnknownOptions(
            console::CommandInvocation const       &invocation,
            std::initializer_list<std::string_view> allowed
        ) {
            for (auto const &[name, value]: invocation.options) {
                (void) value;
                bool known = false;
                for (std::string_view const allowed_name: allowed) {
                    if (name == allowed_name) {
                        known = true;
                        break;
                    }
                }
                if (!known) {
                    return core::fail(core::ErrorCode::InvalidArgument, "Unsupported scene command option: --" + name);
                }
            }
            return SceneTreeRequest{};
        }

        [[nodiscard]] core::Result<scene::ReparentMode> parseModeOption(
            console::CommandInvocation const &invocation
        ) {
            std::string const *mode_text = optionValue(invocation, "mode");
            if (mode_text == nullptr || mode_text->empty()) {
                return scene::ReparentMode::KeepWorld;
            }
            return parseReparentMode(*mode_text);
        }

    } // namespace

    core::Result<scene::ReparentMode> parseReparentMode(std::string_view text) {
        if (text == "keep-world") {
            return scene::ReparentMode::KeepWorld;
        }
        if (text == "keep-local") {
            return scene::ReparentMode::KeepLocal;
        }
        return core::fail(core::ErrorCode::InvalidArgument, "Invalid --mode value. Expected keep-world or keep-local.");
    }

    core::Result<SceneCommandRequest> parseSceneCommand(console::CommandInvocation const &invocation) {
        if (invocation.command_name == "scene-tree") {
            core::Result<SceneCommandRequest> const options = rejectUnknownOptions(invocation, {});
            if (!core::ok(options)) {
                return core::fail(options.error());
            }
            if (!invocation.positional_args.empty()) {
                return core::fail(core::ErrorCode::InvalidArgument, "scene-tree does not accept positional arguments.");
            }
            return SceneTreeRequest{};
        }

        if (invocation.command_name == "select") {
            core::Result<SceneCommandRequest> const options = rejectUnknownOptions(invocation, {});
            if (!core::ok(options)) {
                return core::fail(options.error());
            }
            if (invocation.positional_args.size() != 1U) {
                return core::fail(core::ErrorCode::InvalidArgument, "select expects exactly one entity ref.");
            }
            return SelectRequest{.entity_ref = invocation.positional_args.front()};
        }

        if (invocation.command_name == "reparent") {
            if (hasOption(invocation, "child") || hasOption(invocation, "parent")) {
                return core::fail(
                    core::ErrorCode::InvalidArgument,
                    "reparent expects positional child and parent refs; --child/--parent are not supported."
                );
            }
            core::Result<SceneCommandRequest> const options = rejectUnknownOptions(invocation, {"mode"});
            if (!core::ok(options)) {
                return core::fail(options.error());
            }
            if (invocation.positional_args.size() != 2U) {
                return core::fail(
                    core::ErrorCode::InvalidArgument,
                    "reparent expects child and parent refs: reparent <child-ref> <parent-ref>."
                );
            }

            core::Result<scene::ReparentMode> const mode = parseModeOption(invocation);
            if (!core::ok(mode)) {
                return core::fail(mode.error());
            }

            return ReparentRequest{
                .child_ref  = invocation.positional_args[0],
                .parent_ref = invocation.positional_args[1],
                .mode       = *mode,
            };
        }

        if (invocation.command_name == "camera-reset" || invocation.command_name == "scene.camera.reset") {
            core::Result<SceneCommandRequest> const options = rejectUnknownOptions(invocation, {});
            if (!core::ok(options)) {
                return core::fail(options.error());
            }
            if (invocation.positional_args.size() > 1U) {
                return core::fail(core::ErrorCode::InvalidArgument, "camera-reset accepts at most one camera entity ref.");
            }
            std::optional<std::string> entity_ref;
            if (!invocation.positional_args.empty()) {
                entity_ref = invocation.positional_args.front();
            }
            return CameraResetRequest{
                .entity_ref = std::move(entity_ref),
            };
        }

        if (invocation.command_name == "undo") {
            core::Result<SceneCommandRequest> const options = rejectUnknownOptions(invocation, {});
            if (!core::ok(options)) {
                return core::fail(options.error());
            }
            if (!invocation.positional_args.empty()) {
                return core::fail(core::ErrorCode::InvalidArgument, "undo does not accept positional arguments.");
            }
            return UndoRequest{};
        }

        if (invocation.command_name == "redo") {
            core::Result<SceneCommandRequest> const options = rejectUnknownOptions(invocation, {});
            if (!core::ok(options)) {
                return core::fail(options.error());
            }
            if (!invocation.positional_args.empty()) {
                return core::fail(core::ErrorCode::InvalidArgument, "redo does not accept positional arguments.");
            }
            return RedoRequest{};
        }

        return core::fail(core::ErrorCode::InvalidArgument, "Unsupported scene command: " + invocation.command_name);
    }

} // namespace delta::grfx::command::text
