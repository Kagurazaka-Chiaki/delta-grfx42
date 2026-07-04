#ifndef DELTA_GRFX_FEATURE_CAMERA_COMMANDS_HPP
#define DELTA_GRFX_FEATURE_CAMERA_COMMANDS_HPP

#include "camera/camera.hpp"
#include "command/core/command.hpp"
#include "command/property/property.hpp"
#include "command/property/set_property.hpp"
#include "command/scene/component_property_command.hpp"
#include "math/vector.hpp"
#include "scene/component/registry.hpp"
#include "scene/entity.hpp"
#include "scene/validation.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace delta::grfx::command {

    class SetCameraCommand : public Command {
      public:
        SetCameraCommand(
            scene::SceneComponentRegistry const &scene_registry,
            scene::EntityId                      target_entity,
            camera::Camera                       before_camera,
            camera::Camera                       after_camera
        );
        SetCameraCommand(
            std::string                          name,
            scene::SceneComponentRegistry const &scene_registry,
            scene::EntityId                      target_entity,
            camera::Camera                       before_camera,
            camera::Camera                       after_camera
        );

        [[nodiscard]] std::string_view        name() const noexcept override;
        [[nodiscard]] scene::ValidationStatus validate(CommandContext const &context) const override;
        [[nodiscard]] bool                    isNoop(CommandContext const &context) const noexcept override;

        CommandChangeFlags execute(CommandContext &context) override;
        CommandChangeFlags undo(CommandContext &context) override;
        CommandChangeFlags redo(CommandContext &context) override;

      private:
        std::string                          name_;
        scene::SceneComponentRegistry const *scene_registry_ = nullptr;
        scene::EntityId                      target_entity_;
        camera::Camera                       before_camera_;
        camera::Camera                       after_camera_;
    };

    class ResetCameraCommand : public Command {
      public:
        ResetCameraCommand(
            scene::SceneComponentRegistry const &scene_registry,
            scene::EntityId                      target_entity,
            camera::Camera                       before_camera,
            SelectionState                       before_selection,
            math::Vec3                           world_up
        );

        [[nodiscard]] std::string_view        name() const noexcept override;
        [[nodiscard]] scene::ValidationStatus validate(CommandContext const &context) const override;
        [[nodiscard]] bool                    isNoop(CommandContext const &context) const noexcept override;

        CommandChangeFlags execute(CommandContext &context) override;
        CommandChangeFlags undo(CommandContext &context) override;
        CommandChangeFlags redo(CommandContext &context) override;

      private:
        scene::SceneComponentRegistry const *scene_registry_ = nullptr;
        scene::EntityId                      target_entity_;
        camera::Camera                       before_camera_;
        camera::Camera                       after_camera_;
        command::SelectionState              before_selection_;
        command::SelectionState              after_selection_;
    };

    template<typename T>
    [[nodiscard]] std::unique_ptr<SetPropertyCommand<T>> makeSetCameraPropertyCommand(
        scene::EntityId                        entity,
        scene::SceneComponentRegistry const   &scene_registry,
        PropertyChangeDesc                     desc,
        T                                      before_value,
        T                                      after_value,
        typename SetPropertyCommand<T>::Setter setter
    ) {
        return std::make_unique<SetPropertyCommand<T>>(
            std::move(desc),
            std::move(before_value),
            std::move(after_value),
            std::move(setter),
            sceneComponentEditValidatorForSchemaId(entity, scene_registry, "scene.camera")
        );
    }

} // namespace delta::grfx::command

#endif // DELTA_GRFX_FEATURE_CAMERA_COMMANDS_HPP
