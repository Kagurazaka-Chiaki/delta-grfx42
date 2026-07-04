#include "command/property/schema_set_property.hpp"

#include "command/scene/component_command_binding.hpp"
#include "scene/schema_world_adapter.hpp"
#include "scene/validation.hpp"

#include <utility>

namespace delta::grfx::command {
    namespace {

        [[nodiscard]] scene::ValidationStatus accessStatusToValidation(schema::AccessStatus const &status) {
            if (core::ok(status)) {
                return core::success<scene::ValidationErrorCode>();
            }
            return core::fail(
                scene::ValidationErrorCode::Unknown,
                status.error().message.empty() ? "Schema property access failed." : status.error().message
            );
        }

    } // namespace

    SchemaSetPropertyCommand::SchemaSetPropertyCommand(
        schema::SchemaRegistry const                     &registry,
        scene::SceneComponentRegistry const              &scene_registry,
        std::span<SceneComponentCommandBindingDesc const> component_command_bindings,
        scene::EntityId                                   entity,
        std::string                                       component_id,
        std::string                                       property_id,
        schema::PropertyValue                             before_value,
        schema::PropertyValue                             after_value
    )
        : registry_(&registry)
        , scene_registry_(&scene_registry)
        , component_command_bindings_(component_command_bindings)
        , entity_(entity)
        , component_id_(std::move(component_id))
        , property_id_(std::move(property_id))
        , before_value_(std::move(before_value))
        , after_value_(std::move(after_value)) {
        if (schema::PropertySchema const *property = registry_->findProperty(component_id_, property_id_); property != nullptr) {
            name_ = "Edit " + std::string{property->ui.label.empty() ? property->id : property->ui.label};
        } else {
            name_ = "Edit Property";
        }
    }

    std::string_view SchemaSetPropertyCommand::name() const noexcept {
        return name_;
    }

    scene::ValidationStatus SchemaSetPropertyCommand::validate(CommandContext const &context) const {
        if (registry_ == nullptr || scene_registry_ == nullptr) {
            return core::fail(scene::ValidationErrorCode::Unknown, "Schema registry is missing.");
        }
        if (registry_->findProperty(component_id_, property_id_) == nullptr) {
            return core::fail(scene::ValidationErrorCode::Unknown, "Schema property is missing.");
        }

        scene::ValidationStatus const component = scene::validateCanEditSchemaComponent(
            context.world,
            entity_,
            component_id_,
            *scene_registry_
        );
        if (!core::ok(component)) {
            return component;
        }

        scene::ScenePropertyAccessContext access =
            scene::ScenePropertyAccessContext::create(context.world, entity_, component_id_, *scene_registry_);
        if (!access.valid()) {
            return accessStatusToValidation(access.status());
        }

        return accessStatusToValidation(registry_->validatePropertyValue(component_id_, property_id_, after_value_));
    }

    bool SchemaSetPropertyCommand::isNoop(CommandContext const &) const noexcept {
        return before_value_ == after_value_;
    }

    CommandChangeFlags SchemaSetPropertyCommand::execute(CommandContext &context) {
        if (registry_ == nullptr || scene_registry_ == nullptr || isNoop(context)) {
            return CommandChangeFlags::None;
        }

        scene::ScenePropertyAccessContext access =
            scene::ScenePropertyAccessContext::create(context.world, entity_, component_id_, *scene_registry_);
        if (!access.valid()) {
            return CommandChangeFlags::None;
        }

        schema::PropertyAccessContext        property_context = access.propertyContext();
        schema::SchemaOperationOutcome const result =
            registry_->writeProperty(component_id_, property_id_, property_context, after_value_);
        if (!core::ok(result.status)) {
            return CommandChangeFlags::None;
        }

        schema::AccessStatus const commit_status = access.commit(context.world);
        return core::ok(commit_status) ? changeFlags() : CommandChangeFlags::None;
    }

    CommandChangeFlags SchemaSetPropertyCommand::undo(CommandContext &context) {
        if (registry_ == nullptr || scene_registry_ == nullptr || isNoop(context)) {
            return CommandChangeFlags::None;
        }

        scene::ScenePropertyAccessContext access =
            scene::ScenePropertyAccessContext::create(context.world, entity_, component_id_, *scene_registry_);
        if (!access.valid()) {
            return CommandChangeFlags::None;
        }

        schema::PropertyAccessContext        property_context = access.propertyContext();
        schema::SchemaOperationOutcome const result =
            registry_->writeProperty(component_id_, property_id_, property_context, before_value_);
        if (!core::ok(result.status)) {
            return CommandChangeFlags::None;
        }

        schema::AccessStatus const commit_status = access.commit(context.world);
        return core::ok(commit_status) ? changeFlags() : CommandChangeFlags::None;
    }

    CommandChangeFlags SchemaSetPropertyCommand::redo(CommandContext &context) {
        // schema 属性命令保存了 after value，redo 不重新采样当前属性。
        return execute(context);
    }

    CommandChangeFlags SchemaSetPropertyCommand::changeFlags() const noexcept {
        if (scene_registry_ == nullptr) {
            return CommandChangeFlags::None;
        }
        return sceneComponentCommandChangeFlagsForSchemaId(component_command_bindings_, *scene_registry_, component_id_);
    }

} // namespace delta::grfx::command
