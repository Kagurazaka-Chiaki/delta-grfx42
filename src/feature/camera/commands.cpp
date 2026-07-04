#include "feature/camera/commands.hpp"

#include "command/core/context.hpp"
#include "scene/validation.hpp"

#include <utility>

#include "feature/camera/world_camera.hpp"

namespace delta::grfx::command {
    namespace {

        [[nodiscard]] bool camerasEqual(camera::Camera const &lhs, camera::Camera const &rhs) noexcept {
            return math::isNearlyEqual(lhs.cameraToWorld(), rhs.cameraToWorld()) &&
                   camera::projectionsNearlyEqual(lhs.projection(), rhs.projection());
        }

        [[nodiscard]] bool selectionsEqual(SelectionState lhs, SelectionState rhs) noexcept {
            return lhs.entity == rhs.entity;
        }

    } // namespace

    SetCameraCommand::SetCameraCommand(
        scene::SceneComponentRegistry const &scene_registry,
        scene::EntityId                      target_entity,
        camera::Camera                       before_camera,
        camera::Camera                       after_camera
    )
        : SetCameraCommand("Edit Camera", scene_registry, target_entity, before_camera, after_camera) {
    }

    SetCameraCommand::SetCameraCommand(
        std::string                          name,
        scene::SceneComponentRegistry const &scene_registry,
        scene::EntityId                      target_entity,
        camera::Camera                       before_camera,
        camera::Camera                       after_camera
    )
        : name_(std::move(name))
        , scene_registry_(&scene_registry)
        , target_entity_(target_entity)
        , before_camera_(before_camera)
        , after_camera_(after_camera) {
    }

    std::string_view SetCameraCommand::name() const noexcept {
        return name_;
    }

    scene::ValidationStatus SetCameraCommand::validate(CommandContext const &context) const {
        if (scene_registry_ == nullptr) {
            return core::fail(scene::ValidationErrorCode::Unknown, "Scene component registry is missing.");
        }
        return scene::validateHasComponent(context.world, target_entity_, *scene_registry_, "scene.camera");
    }

    bool SetCameraCommand::isNoop(CommandContext const &context) const noexcept {
        if (!scene::hasCamera(context.world, target_entity_)) {
            return true;
        }
        return camerasEqual(before_camera_, after_camera_);
    }

    CommandChangeFlags SetCameraCommand::execute(CommandContext &context) {
        scene::setCamera(context.world, target_entity_, after_camera_);
        return CommandChangeFlags::Camera;
    }

    CommandChangeFlags SetCameraCommand::undo(CommandContext &context) {
        scene::setCamera(context.world, target_entity_, before_camera_);
        return CommandChangeFlags::Camera;
    }

    CommandChangeFlags SetCameraCommand::redo(CommandContext &context) {
        // 相机命令保存了 after camera，redo 不重新读取 editor 状态。
        scene::setCamera(context.world, target_entity_, after_camera_);
        return CommandChangeFlags::Camera;
    }

    ResetCameraCommand::ResetCameraCommand(
        scene::SceneComponentRegistry const &scene_registry,
        scene::EntityId                      target_entity,
        camera::Camera                       before_camera,
        SelectionState                       before_selection,
        math::Vec3                           world_up
    )
        : scene_registry_(&scene_registry)
        , target_entity_(target_entity)
        , before_camera_(before_camera)
        , after_camera_(before_camera)
        , before_selection_(before_selection)
        , after_selection_{.entity = target_entity} {
        after_camera_.setCameraToWorld(scene::defaultCameraToWorld(world_up));
    }

    std::string_view ResetCameraCommand::name() const noexcept {
        return "Reset Camera";
    }

    scene::ValidationStatus ResetCameraCommand::validate(CommandContext const &context) const {
        if (scene_registry_ == nullptr) {
            return core::fail(scene::ValidationErrorCode::Unknown, "Scene component registry is missing.");
        }
        return scene::validateHasComponent(context.world, target_entity_, *scene_registry_, "scene.camera");
    }

    bool ResetCameraCommand::isNoop(CommandContext const &context) const noexcept {
        if (!scene::hasCamera(context.world, target_entity_)) {
            return true;
        }
        return camerasEqual(before_camera_, after_camera_) && selectionsEqual(before_selection_, after_selection_);
    }

    CommandChangeFlags ResetCameraCommand::execute(CommandContext &context) {
        scene::setCamera(context.world, target_entity_, after_camera_);
        context.selection = after_selection_;
        return CommandChangeFlags::Camera | CommandChangeFlags::Selection;
    }

    CommandChangeFlags ResetCameraCommand::undo(CommandContext &context) {
        scene::setCamera(context.world, target_entity_, before_camera_);
        context.selection = before_selection_;
        return CommandChangeFlags::Camera | CommandChangeFlags::Selection;
    }

    CommandChangeFlags ResetCameraCommand::redo(CommandContext &context) {
        // reset 的目标 pose 和 selection 已固定，redo 只重放这份结果。
        scene::setCamera(context.world, target_entity_, after_camera_);
        context.selection = after_selection_;
        return CommandChangeFlags::Camera | CommandChangeFlags::Selection;
    }

} // namespace delta::grfx::command
