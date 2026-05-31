#ifndef DELTA_GRFX_COMMAND_SCENE_REPARENT_HPP
#define DELTA_GRFX_COMMAND_SCENE_REPARENT_HPP

#include "command/core/command.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/hierarchy.hpp"

#include <optional>
#include <string_view>

namespace delta::grfx::command {

    class ReparentEntityCommand : public Command {
      public:
        ReparentEntityCommand(
            scene::EntityId                entity,
            std::optional<scene::EntityId> parent,
            scene::ReparentMode            mode
        ) noexcept;

        [[nodiscard]] std::string_view        name() const noexcept override;
        [[nodiscard]] scene::ValidationStatus validate(CommandContext const &context) const override;
        [[nodiscard]] bool                    isNoop(CommandContext const &context) const noexcept override;

        CommandChangeFlags execute(CommandContext &context) override;
        CommandChangeFlags undo(CommandContext &context) override;
        CommandChangeFlags redo(CommandContext &context) override;

      private:
        struct TransformState {
            bool                      had_transform = false;
            scene::TransformComponent transform{};
        };

        [[nodiscard]] TransformState captureTransform(scene::World const &world) const noexcept;
        void                         restoreState(
            scene::World                  &world,
            std::optional<scene::EntityId> parent,
            TransformState                 transform
        ) const;
        [[nodiscard]] CommandChangeFlags changeFlags() const noexcept;

        scene::EntityId                entity_;
        std::optional<scene::EntityId> parent_;
        scene::ReparentMode            mode_ = scene::ReparentMode::KeepLocal;

        bool                           captured_ = false;
        std::optional<scene::EntityId> before_parent_;
        std::optional<scene::EntityId> after_parent_;
        TransformState                 before_transform_{};
        TransformState                 after_transform_{};
    };

} // namespace delta::grfx::command

#endif // DELTA_GRFX_COMMAND_SCENE_REPARENT_HPP
