#include "console/adapter/editor/session.hpp"

#include "command/text/scene_command_parser.hpp"
#include "command/text/scene_command_request.hpp"
#include "core/result.hpp"
#include "editor/editor_command_host.hpp"
#include "editor/editor_selection.hpp"
#include "scene/entity_ref.hpp"
#include "scene/parent_ref.hpp"
#include "scene/tree_format.hpp"
#include "scene/world.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

#include "console/cmd/help.hpp"
#include "console/core/parser.hpp"
#include "feature/camera/world_camera.hpp"

namespace delta::grfx::console {
    namespace {

        [[nodiscard]] CommandReport failureReport(
            int         exit_code,
            std::string message,
            std::string category
        ) {
            return {
                .exit_code      = exit_code,
                .stdout_lines   = {},
                .stderr_lines   = {std::move(message)},
                .artifacts      = {},
                .error_category = std::move(category),
            };
        }

    } // namespace

    EditorConsoleSession::EditorConsoleSession() {
        registerHelpCommand(kernel_);
        registerClearCommand(kernel_);
        registerCommands();
    }

    EditorConsoleExecutionReport EditorConsoleSession::execute(
        std::string_view           line,
        scene::World              &world,
        editor::EditorSelection   &selection,
        editor::EditorCommandHost &command_host
    ) {
        current_world_        = &world;
        current_selection_    = &selection;
        current_command_host_ = &command_host;
        pending_flags_        = command::CommandChangeFlags::None;

        ConsoleParser const                   parser;
        core::Result<CommandInvocation> const invocation = parser.parseLine(line, CommandSource::Editor);

        CommandReport result;
        if (!core::ok(invocation)) {
            result = failureReport(2, invocation.error().message, "parse");
        } else {
            result = kernel_.execute(*invocation);
        }

        command::CommandChangeFlags const flags = pending_flags_;
        current_world_                          = nullptr;
        current_selection_                      = nullptr;
        current_command_host_                   = nullptr;
        pending_flags_                          = command::CommandChangeFlags::None;
        return EditorConsoleExecutionReport{
            .result = std::move(result),
            .flags  = flags,
        };
    }

    void EditorConsoleSession::registerCommands() {
        kernel_.registerCommand(
            CommandSpec{
                .name                = "scene-tree",
                .aliases             = {},
                .help                = "Print current editor scene hierarchy.",
                .allowed_options     = {},
                .min_positional_args = 0,
                .max_positional_args = 0,
            },
            [this](CommandInvocation const &invocation) {
                return sceneCommand(invocation);
            }
        );
        kernel_.registerCommand(
            CommandSpec{
                .name                = "select",
                .aliases             = {},
                .help                = "Select an entity by guid, name, or stable path.",
                .allowed_options     = {},
                .min_positional_args = 1,
                .max_positional_args = 1,
            },
            [this](CommandInvocation const &invocation) {
                return sceneCommand(invocation);
            }
        );
        kernel_.registerCommand(
            CommandSpec{
                .name                = "reparent",
                .aliases             = {},
                .help                = "Reparent an entity: reparent <child> <parent|root> --mode keep-world|keep-local.",
                .allowed_options     = {"mode"},
                .min_positional_args = 2,
                .max_positional_args = 2,
            },
            [this](CommandInvocation const &invocation) {
                return sceneCommand(invocation);
            }
        );
        kernel_.registerCommand(
            CommandSpec{
                .name                = "camera-reset",
                .aliases             = {"scene.camera.reset"},
                .help                = "Reset selected or specified camera pose.",
                .allowed_options     = {},
                .min_positional_args = 0,
                .max_positional_args = 1,
            },
            [this](CommandInvocation const &invocation) {
                return sceneCommand(invocation);
            }
        );
        kernel_.registerCommand(
            CommandSpec{
                .name                = "undo",
                .aliases             = {},
                .help                = "Undo the last scene command.",
                .allowed_options     = {},
                .min_positional_args = 0,
                .max_positional_args = 0,
            },
            [this](CommandInvocation const &invocation) {
                return sceneCommand(invocation);
            }
        );
        kernel_.registerCommand(
            CommandSpec{
                .name                = "redo",
                .aliases             = {},
                .help                = "Redo the last undone scene command.",
                .allowed_options     = {},
                .min_positional_args = 0,
                .max_positional_args = 0,
            },
            [this](CommandInvocation const &invocation) {
                return sceneCommand(invocation);
            }
        );
    }

    CommandReport EditorConsoleSession::sceneCommand(CommandInvocation const &invocation) {
        core::Result<command::text::SceneCommandRequest> const request = command::text::parseSceneCommand(invocation);
        if (!core::ok(request)) {
            return failureReport(2, request.error().message, "schema");
        }
        return executeRequest(*request);
    }

    CommandReport EditorConsoleSession::executeRequest(command::text::SceneCommandRequest const &request) {
        return std::visit(
            [this](auto const &typed_request) -> CommandReport {
                using RequestT = std::decay_t<decltype(typed_request)>;
                if constexpr (std::is_same_v<RequestT, command::text::SceneTreeRequest>) {
                    return sceneTreeRequest(typed_request);
                } else if constexpr (std::is_same_v<RequestT, command::text::SelectRequest>) {
                    return selectRequest(typed_request);
                } else if constexpr (std::is_same_v<RequestT, command::text::ReparentRequest>) {
                    return reparentRequest(typed_request);
                } else if constexpr (std::is_same_v<RequestT, command::text::CameraResetRequest>) {
                    return cameraResetRequest(typed_request);
                } else if constexpr (std::is_same_v<RequestT, command::text::UndoRequest>) {
                    return undoRequest(typed_request);
                } else if constexpr (std::is_same_v<RequestT, command::text::RedoRequest>) {
                    return redoRequest(typed_request);
                }
            },
            request
        );
    }

    CommandReport EditorConsoleSession::sceneTreeRequest(command::text::SceneTreeRequest const &request) {
        (void) request;
        if (current_world_ == nullptr) {
            return failureReport(1, "Editor console is not attached to a scene.", "runtime");
        }

        CommandReport result;
        result.stdout_lines   = scene::formatSceneTree(*current_world_);
        result.error_category = "ok";
        return result;
    }

    CommandReport EditorConsoleSession::selectRequest(command::text::SelectRequest const &request) {
        if (current_world_ == nullptr || current_selection_ == nullptr) {
            return failureReport(1, "Editor console is not attached to a scene.", "runtime");
        }

        core::Result<scene::EntityId> const entity = scene::resolveEntityRef(*current_world_, request.entity_ref);
        if (!core::ok(entity)) {
            return failureReport(1, entity.error().message, "scene");
        }

        current_selection_->entity = *entity;
        pending_flags_ |= command::CommandChangeFlags::Selection;

        CommandReport result;
        result.stdout_lines.push_back("selected: " + scene::entityRefLabel(*current_world_, *entity));
        result.error_category = "ok";
        return result;
    }

    CommandReport EditorConsoleSession::reparentRequest(command::text::ReparentRequest const &request) {
        if (current_world_ == nullptr || current_selection_ == nullptr || current_command_host_ == nullptr) {
            return failureReport(1, "Editor console is not attached to a scene.", "runtime");
        }

        auto const child = scene::resolveEntityRef(*current_world_, request.child_ref);
        if (!core::ok(child)) {
            return failureReport(1, child.error().message, "scene");
        }

        auto const parent = scene::resolveParentRef(*current_world_, request.parent_ref);
        if (!core::ok(parent)) {
            return failureReport(1, parent.error().message, "scene");
        }

        scene::ValidationStatus const validation = scene::canSetParent(*current_world_, *child, *parent);
        if (!core::ok(validation)) {
            return failureReport(1, validation.error().message, "scene");
        }

        command::CommandChangeFlags const flags = current_command_host_->reparentEntityWithMode(
            *current_world_,
            *current_selection_,
            *child,
            *parent,
            request.mode
        );
        pending_flags_ |= flags;

        CommandReport result;
        result.stdout_lines.push_back(
            "reparented: " + scene::entityRefLabel(*current_world_, *child) + " -> " +
            (parent->has_value() ? scene::entityRefLabel(*current_world_, **parent) : std::string{"root"})
        );
        result.error_category = "ok";
        return result;
    }

    CommandReport EditorConsoleSession::cameraResetRequest(command::text::CameraResetRequest const &request) {
        if (current_world_ == nullptr || current_selection_ == nullptr || current_command_host_ == nullptr) {
            return failureReport(1, "Editor console is not attached to a scene.", "runtime");
        }

        scene::EntityId target;
        if (request.entity_ref.has_value()) {
            core::Result<scene::EntityId> const entity = scene::resolveEntityRef(*current_world_, *request.entity_ref);
            if (!core::ok(entity)) {
                return failureReport(1, entity.error().message, "scene");
            }
            target = *entity;
        } else {
            if (!current_selection_->hasSelection()) {
                return failureReport(1, "camera-reset requires a selected camera or explicit camera entity ref.", "scene");
            }
            target = current_selection_->entity;
        }

        if (!scene::hasCamera(*current_world_, target)) {
            return failureReport(1, scene::entityRefLabel(*current_world_, target) + " is not a camera.", "scene");
        }

        command::CommandChangeFlags const flags =
            current_command_host_->resetCamera(*current_world_, *current_selection_, target);
        pending_flags_ |= flags;

        CommandReport result;
        result.stdout_lines.push_back("camera reset: " + scene::entityRefLabel(*current_world_, target));
        result.error_category = "ok";
        return result;
    }

    CommandReport EditorConsoleSession::undoRequest(command::text::UndoRequest const &request) {
        (void) request;
        if (current_world_ == nullptr || current_selection_ == nullptr || current_command_host_ == nullptr) {
            return failureReport(1, "Editor console is not attached to a scene.", "runtime");
        }

        command::CommandChangeFlags const flags =
            current_command_host_->executeAction(*current_world_, *current_selection_, "edit.undo");
        pending_flags_ |= flags;

        CommandReport result;
        result.stdout_lines.push_back(command::hasAny(flags) ? "undo" : "nothing to undo");
        result.error_category = "ok";
        return result;
    }

    CommandReport EditorConsoleSession::redoRequest(command::text::RedoRequest const &request) {
        (void) request;
        if (current_world_ == nullptr || current_selection_ == nullptr || current_command_host_ == nullptr) {
            return failureReport(1, "Editor console is not attached to a scene.", "runtime");
        }

        command::CommandChangeFlags const flags =
            current_command_host_->executeAction(*current_world_, *current_selection_, "edit.redo");
        pending_flags_ |= flags;

        CommandReport result;
        result.stdout_lines.push_back(command::hasAny(flags) ? "redo" : "nothing to redo");
        result.error_category = "ok";
        return result;
    }

} // namespace delta::grfx::console
