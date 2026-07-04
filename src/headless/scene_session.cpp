#include "headless/scene_session.hpp"

#include "command/core/command.hpp"
#include "command/scene/reparent.hpp"
#include "command/text/scene_command_request.hpp"
#include "core/result.hpp"
#include "scene/entity_ref.hpp"
#include "scene/hierarchy.hpp"
#include "scene/parent_ref.hpp"
#include "scene/tree_format.hpp"

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

#include "feature/builtin.hpp"
#include "feature/camera/commands.hpp"
#include "feature/camera/world_camera.hpp"
#include "persist/scene/scene_file.hpp"

namespace delta::grfx::headless {
    namespace {

        [[nodiscard]] HeadlessCommandReport failure(core::ErrorCode code, std::string message) {
            return HeadlessCommandReport{
                .status       = core::fail(code, std::move(message)),
                .stdout_lines = {},
                .flags        = command::CommandChangeFlags::None,
                .dirty        = false,
            };
        }

        [[nodiscard]] HeadlessCommandReport success(
            std::vector<std::string>    lines,
            command::CommandChangeFlags flags = command::CommandChangeFlags::None,
            bool                        dirty = false
        ) {
            return HeadlessCommandReport{
                .status       = {},
                .stdout_lines = std::move(lines),
                .flags        = flags,
                .dirty        = dirty,
            };
        }

    } // namespace

    core::Status SceneCommandSession::loadScene(std::filesystem::path const &path) {
        core::Status const status = persist::scene::loadSceneFile(world_, path);
        if (!core::ok(status)) {
            return status;
        }

        scene_path_ = path;
        selection_  = {};
        executor_.clear();
        dirty_ = false;
        return {};
    }

    core::Status SceneCommandSession::saveScene(std::filesystem::path const &path) {
        core::Status const status = persist::scene::saveSceneFile(world_, path);
        if (core::ok(status)) {
            dirty_ = false;
        }
        return status;
    }

    HeadlessCommandReport SceneCommandSession::sceneTree() const {
        return success(scene::formatSceneTree(world_));
    }

    HeadlessCommandReport SceneCommandSession::select(std::string_view entity_ref) {
        core::Result<scene::EntityId> const entity = scene::resolveEntityRef(world_, entity_ref);
        if (!core::ok(entity)) {
            return failure(entity.error().code, entity.error().message);
        }

        selection_.entity = *entity;
        return success({"selected: " + scene::entityRefLabel(world_, *entity)}, command::CommandChangeFlags::Selection);
    }

    HeadlessCommandReport SceneCommandSession::reparent(
        std::string_view    child_ref,
        std::string_view    parent_ref,
        scene::ReparentMode mode
    ) {
        core::Result<scene::EntityId> const child = scene::resolveEntityRef(world_, child_ref);
        if (!core::ok(child)) {
            return failure(child.error().code, child.error().message);
        }

        core::Result<std::optional<scene::EntityId>> const parent = scene::resolveParentRef(world_, parent_ref);
        if (!core::ok(parent)) {
            return failure(parent.error().code, parent.error().message);
        }

        scene::ValidationStatus const validation = scene::canSetParent(world_, *child, *parent);
        if (!core::ok(validation)) {
            return failure(core::ErrorCode::InvalidArgument, validation.error().message);
        }

        command::SceneCommandOutcome const command_result = executor_.executeCommand(
            world_,
            selection_,
            std::make_unique<command::ReparentEntityCommand>(*child, *parent, mode)
        );
        bool const changed = command::hasAny(command_result.flags);
        if (changed) {
            dirty_ = true;
        }

        return success(
            {
                "reparented: " + scene::entityRefLabel(world_, *child) + " -> " +
                    (parent->has_value() ? scene::entityRefLabel(world_, **parent) : std::string{"root"}),
            },
            command_result.flags,
            changed
        );
    }

    HeadlessCommandReport SceneCommandSession::resetCamera(std::string_view entity_ref) {
        core::Result<scene::EntityId> const entity = scene::resolveEntityRef(world_, entity_ref);
        if (!core::ok(entity)) {
            return failure(entity.error().code, entity.error().message);
        }
        if (!scene::hasCamera(world_, *entity)) {
            return failure(core::ErrorCode::InvalidArgument, scene::entityRefLabel(world_, *entity) + " is not a camera.");
        }

        auto const                        &scene_registry = feature::builtinFeatureCatalog().sceneComponentRegistry();
        command::SceneCommandOutcome const command_result = executor_.executeCommand(
            world_,
            selection_,
            std::make_unique<command::ResetCameraCommand>(
                scene_registry,
                *entity,
                scene::camera(world_, *entity),
                selection_,
                world_.settings().world_up
            )
        );
        bool const changed = command::hasAny(command_result.flags);
        if (changed) {
            dirty_ = true;
        }

        return success(
            {"camera reset: " + scene::entityRefLabel(world_, *entity)},
            command_result.flags,
            changed
        );
    }

    HeadlessCommandReport SceneCommandSession::execute(command::text::SceneCommandRequest const &request) {
        return std::visit(
            [this](auto const &typed_request) -> HeadlessCommandReport {
                using RequestT = std::decay_t<decltype(typed_request)>;
                if constexpr (std::is_same_v<RequestT, command::text::SceneTreeRequest>) {
                    return sceneTree();
                } else if constexpr (std::is_same_v<RequestT, command::text::SelectRequest>) {
                    return select(typed_request.entity_ref);
                } else if constexpr (std::is_same_v<RequestT, command::text::ReparentRequest>) {
                    return reparent(typed_request.child_ref, typed_request.parent_ref, typed_request.mode);
                } else if constexpr (std::is_same_v<RequestT, command::text::CameraResetRequest>) {
                    if (!typed_request.entity_ref.has_value()) {
                        return failure(core::ErrorCode::InvalidArgument, "camera-reset requires a camera entity ref.");
                    }
                    return resetCamera(*typed_request.entity_ref);
                } else if constexpr (std::is_same_v<RequestT, command::text::UndoRequest>) {
                    command::SceneCommandOutcome const result = executor_.undo(world_, selection_);
                    if (command::hasAny(result.flags)) {
                        dirty_ = true;
                    }
                    return success({"undo: " + std::string{executor_.redoName()}}, result.flags, command::hasAny(result.flags));
                } else if constexpr (std::is_same_v<RequestT, command::text::RedoRequest>) {
                    command::SceneCommandOutcome const result = executor_.redo(world_, selection_);
                    if (command::hasAny(result.flags)) {
                        dirty_ = true;
                    }
                    return success({"redo: " + std::string{executor_.undoName()}}, result.flags, command::hasAny(result.flags));
                }
            },
            request
        );
    }

    bool SceneCommandSession::dirty() const noexcept {
        return dirty_;
    }

} // namespace delta::grfx::headless
