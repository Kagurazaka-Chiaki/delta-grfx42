#include "editor/console/session.hpp"

#include "command/scene/reparent.hpp"
#include "command/text/scene_command_parser.hpp"
#include "command/text/scene_command_request.hpp"
#include "core/result.hpp"
#include "editor/editor_command_host.hpp"
#include "editor/editor_selection.hpp"
#include "scene/entity_ref.hpp"
#include "scene/parent_ref.hpp"
#include "scene/tree_format.hpp"
#include "scene/world.hpp"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

#include "console/cmd/help.hpp"
#include "console/core/parser.hpp"

namespace delta::grfx::editor {
    namespace {

        [[nodiscard]] console::CommandResult failureResult(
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
        console::registerHelpCommand(kernel_);
        console::registerClearCommand(kernel_);
        registerCommands();
    }

    EditorConsoleExecutionResult EditorConsoleSession::execute(
        std::string_view   line,
        scene::World      &world,
        EditorSelection   &selection,
        EditorCommandHost &command_host
    ) {
        current_world_        = &world;
        current_selection_    = &selection;
        current_command_host_ = &command_host;
        pending_flags_        = command::CommandChangeFlags::None;

        console::ConsoleParser const                   parser;
        core::Result<console::CommandInvocation> const invocation =
            parser.parseLine(line, console::CommandSource::Editor);

        console::CommandResult result;
        if (!core::ok(invocation)) {
            result = failureResult(2, invocation.error().message, "parse");
        } else {
            result = kernel_.execute(*invocation);
        }

        command::CommandChangeFlags const flags = pending_flags_;
        current_world_                          = nullptr;
        current_selection_                      = nullptr;
        current_command_host_                   = nullptr;
        pending_flags_                          = command::CommandChangeFlags::None;
        return EditorConsoleExecutionResult{
            .result = std::move(result),
            .flags  = flags,
        };
    }

    void EditorConsoleSession::registerCommands() {
        kernel_.registerCommand(
            console::CommandSpec{
                .name                = "scene-tree",
                .aliases             = {},
                .help                = "Print current editor scene hierarchy.",
                .allowed_options     = {},
                .min_positional_args = 0,
                .max_positional_args = 0,
            },
            [this](console::CommandInvocation const &invocation) {
                return sceneCommand(invocation);
            }
        );
        kernel_.registerCommand(
            console::CommandSpec{
                .name                = "select",
                .aliases             = {},
                .help                = "Select an entity by guid, name, or stable path.",
                .allowed_options     = {},
                .min_positional_args = 1,
                .max_positional_args = 1,
            },
            [this](console::CommandInvocation const &invocation) {
                return sceneCommand(invocation);
            }
        );
        kernel_.registerCommand(
            console::CommandSpec{
                .name                = "reparent",
                .aliases             = {},
                .help                = "Reparent an entity: reparent <child> <parent|root> --mode keep-world|keep-local.",
                .allowed_options     = {"mode"},
                .min_positional_args = 2,
                .max_positional_args = 2,
            },
            [this](console::CommandInvocation const &invocation) {
                return sceneCommand(invocation);
            }
        );
        kernel_.registerCommand(
            console::CommandSpec{
                .name                = "undo",
                .aliases             = {},
                .help                = "Undo the last scene command.",
                .allowed_options     = {},
                .min_positional_args = 0,
                .max_positional_args = 0,
            },
            [this](console::CommandInvocation const &invocation) {
                return sceneCommand(invocation);
            }
        );
        kernel_.registerCommand(
            console::CommandSpec{
                .name                = "redo",
                .aliases             = {},
                .help                = "Redo the last undone scene command.",
                .allowed_options     = {},
                .min_positional_args = 0,
                .max_positional_args = 0,
            },
            [this](console::CommandInvocation const &invocation) {
                return sceneCommand(invocation);
            }
        );
    }

    console::CommandResult EditorConsoleSession::sceneCommand(console::CommandInvocation const &invocation) {
        core::Result<command::text::SceneCommandRequest> const request = command::text::parseSceneCommand(invocation);
        if (!core::ok(request)) {
            return failureResult(2, request.error().message, "schema");
        }
        return executeRequest(*request);
    }

    console::CommandResult EditorConsoleSession::executeRequest(command::text::SceneCommandRequest const &request) {
        return std::visit(
            [this](auto const &typed_request) -> console::CommandResult {
                using RequestT = std::decay_t<decltype(typed_request)>;
                if constexpr (std::is_same_v<RequestT, command::text::SceneTreeRequest>) {
                    return sceneTreeRequest(typed_request);
                } else if constexpr (std::is_same_v<RequestT, command::text::SelectRequest>) {
                    return selectRequest(typed_request);
                } else if constexpr (std::is_same_v<RequestT, command::text::ReparentRequest>) {
                    return reparentRequest(typed_request);
                } else if constexpr (std::is_same_v<RequestT, command::text::UndoRequest>) {
                    return undoRequest(typed_request);
                } else if constexpr (std::is_same_v<RequestT, command::text::RedoRequest>) {
                    return redoRequest(typed_request);
                }
            },
            request
        );
    }

    console::CommandResult EditorConsoleSession::sceneTreeRequest(command::text::SceneTreeRequest const &request) {
        (void) request;
        if (current_world_ == nullptr) {
            return failureResult(1, "Editor console is not attached to a scene.", "runtime");
        }

        console::CommandResult result;
        result.stdout_lines   = scene::formatSceneTree(*current_world_);
        result.error_category = "ok";
        return result;
    }

    console::CommandResult EditorConsoleSession::selectRequest(command::text::SelectRequest const &request) {
        if (current_world_ == nullptr || current_selection_ == nullptr) {
            return failureResult(1, "Editor console is not attached to a scene.", "runtime");
        }

        core::Result<scene::EntityId> const entity = scene::resolveEntityRef(*current_world_, request.entity_ref);
        if (!core::ok(entity)) {
            return failureResult(1, entity.error().message, "scene");
        }

        current_selection_->entity = *entity;
        pending_flags_ |= command::CommandChangeFlags::Selection;

        console::CommandResult result;
        result.stdout_lines.push_back("selected: " + scene::entityRefLabel(*current_world_, *entity));
        result.error_category = "ok";
        return result;
    }

    console::CommandResult EditorConsoleSession::reparentRequest(command::text::ReparentRequest const &request) {
        if (current_world_ == nullptr || current_selection_ == nullptr || current_command_host_ == nullptr) {
            return failureResult(1, "Editor console is not attached to a scene.", "runtime");
        }

        core::Result<scene::EntityId> const child = scene::resolveEntityRef(*current_world_, request.child_ref);
        if (!core::ok(child)) {
            return failureResult(1, child.error().message, "scene");
        }

        core::Result<std::optional<scene::EntityId>> const parent =
            scene::resolveParentRef(*current_world_, request.parent_ref);
        if (!core::ok(parent)) {
            return failureResult(1, parent.error().message, "scene");
        }

        scene::ValidationStatus const validation = scene::canSetParent(*current_world_, *child, *parent);
        if (!core::ok(validation)) {
            return failureResult(1, validation.error().message, "scene");
        }

        command::CommandChangeFlags const flags = current_command_host_->executeCommand(
            *current_world_,
            *current_selection_,
            std::make_unique<command::ReparentEntityCommand>(*child, *parent, request.mode)
        );
        pending_flags_ |= flags;

        console::CommandResult result;
        result.stdout_lines.push_back(
            "reparented: " + scene::entityRefLabel(*current_world_, *child) + " -> " +
            (parent->has_value() ? scene::entityRefLabel(*current_world_, **parent) : std::string{"root"})
        );
        result.error_category = "ok";
        return result;
    }

    console::CommandResult EditorConsoleSession::undoRequest(command::text::UndoRequest const &request) {
        (void) request;
        if (current_world_ == nullptr || current_selection_ == nullptr || current_command_host_ == nullptr) {
            return failureResult(1, "Editor console is not attached to a scene.", "runtime");
        }

        command::CommandChangeFlags const flags =
            current_command_host_->executeAction(*current_world_, *current_selection_, "edit.undo");
        pending_flags_ |= flags;

        console::CommandResult result;
        result.stdout_lines.push_back(command::hasAny(flags) ? "undo" : "nothing to undo");
        result.error_category = "ok";
        return result;
    }

    console::CommandResult EditorConsoleSession::redoRequest(command::text::RedoRequest const &request) {
        (void) request;
        if (current_world_ == nullptr || current_selection_ == nullptr || current_command_host_ == nullptr) {
            return failureResult(1, "Editor console is not attached to a scene.", "runtime");
        }

        command::CommandChangeFlags const flags =
            current_command_host_->executeAction(*current_world_, *current_selection_, "edit.redo");
        pending_flags_ |= flags;

        console::CommandResult result;
        result.stdout_lines.push_back(command::hasAny(flags) ? "redo" : "nothing to redo");
        result.error_category = "ok";
        return result;
    }

} // namespace delta::grfx::editor
