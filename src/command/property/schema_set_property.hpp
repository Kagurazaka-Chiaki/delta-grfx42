#ifndef DELTA_GRFX_COMMAND_SCHEMA_SET_PROPERTY_HPP
#define DELTA_GRFX_COMMAND_SCHEMA_SET_PROPERTY_HPP

#include "command/core/command.hpp"
#include "command/scene/component_command_binding.hpp"
#include "scene/component/registry.hpp"
#include "scene/entity.hpp"

#include <span>
#include <string>
#include <string_view>

#include "schema/runtime/registry.hpp"
#include "schema/value.hpp"

namespace delta::grfx::command {

    class SchemaSetPropertyCommand : public Command {
      public:
        SchemaSetPropertyCommand(
            schema::SchemaRegistry const                     &registry,
            scene::SceneComponentRegistry const              &scene_registry,
            std::span<SceneComponentCommandBindingDesc const> component_command_bindings,
            scene::EntityId                                   entity,
            std::string                                       component_id,
            std::string                                       property_id,
            schema::PropertyValue                             before_value,
            schema::PropertyValue                             after_value
        );

        [[nodiscard]] std::string_view        name() const noexcept override;
        [[nodiscard]] scene::ValidationStatus validate(CommandContext const &context) const override;
        [[nodiscard]] bool                    isNoop(CommandContext const &context) const noexcept override;

        CommandChangeFlags execute(CommandContext &context) override;
        CommandChangeFlags undo(CommandContext &context) override;
        CommandChangeFlags redo(CommandContext &context) override;

      private:
        [[nodiscard]] CommandChangeFlags changeFlags() const noexcept;

        schema::SchemaRegistry const                     *registry_       = nullptr;
        scene::SceneComponentRegistry const              *scene_registry_ = nullptr;
        std::span<SceneComponentCommandBindingDesc const> component_command_bindings_;
        scene::EntityId                                   entity_;
        std::string                                       component_id_;
        std::string                                       property_id_;
        std::string                                       name_;
        schema::PropertyValue                             before_value_;
        schema::PropertyValue                             after_value_;
    };

} // namespace delta::grfx::command

#endif // DELTA_GRFX_COMMAND_SCHEMA_SET_PROPERTY_HPP
