#include "scene/schema_world_adapter.hpp"

#include "scene/component/registry.hpp"
#include "scene/world.hpp"

#include <optional>
#include <string>

namespace delta::grfx::scene {
    namespace {

        [[nodiscard]] schema::AccessStatus missingComponentDraftOpsStatus() {
            return core::fail(schema::AccessErrorCode::ValidationFailed, "Component draft ops are missing.");
        }

        [[nodiscard]] schema::AccessStatus missingComponentDraftStatus() {
            return core::fail(schema::AccessErrorCode::ValidationFailed, "Component draft is missing.");
        }

        [[nodiscard]] schema::AccessStatus validationStatus(ValidationStatus const &validation) {
            if (core::ok(validation)) {
                return core::success<schema::AccessErrorCode>();
            }
            return core::fail(schema::AccessErrorCode::ValidationFailed, validation.error().message);
        }

    } // namespace

    ScenePropertyAccessContext ScenePropertyAccessContext::create(
        World const                  &world,
        EntityId                      entity,
        std::string_view              component_id,
        SceneComponentRegistry const &registry
    ) {
        ScenePropertyAccessContext context{};
        context.entity_   = entity;
        context.registry_ = &registry;

        SceneComponentRegistryEntry const *entry = registry.findBySchemaId(component_id);
        if (entry == nullptr) {
            context.status_ = core::fail(
                schema::AccessErrorCode::PropertyNotFound,
                "Scene component schema id was not found."
            );
            return context;
        }
        context.entry_ = entry;

        context.status_ = validationStatus(validateHasComponent(world, entity, registry, entry->schema.contract.id));
        if (!core::ok(context.status_)) {
            return context;
        }

        if (entry->ops.create_draft == nullptr) {
            context.status_ = missingComponentDraftOpsStatus();
            return context;
        }

        context.draft_ = entry->ops.create_draft(world, entity);
        if (context.draft_.object == nullptr) {
            context.status_ = missingComponentDraftStatus();
        }

        return context;
    }

    schema::AccessStatus const &ScenePropertyAccessContext::status() const noexcept {
        return status_;
    }

    bool ScenePropertyAccessContext::valid() const noexcept {
        return core::ok(status_);
    }

    schema::PropertyAccessContext ScenePropertyAccessContext::propertyContext() {
        if (!core::ok(status_)) {
            return {};
        }

        return schema::PropertyAccessContext{
            .read_object  = schema::ConstObjectRef{draft_.object},
            .write_object = schema::ObjectRef{draft_.object},
        };
    }

    schema::PropertyAccessContext ScenePropertyAccessContext::propertyContext() const {
        if (!core::ok(status_)) {
            return {};
        }

        return schema::PropertyAccessContext{
            .read_object  = schema::ConstObjectRef{draft_.object},
            .write_object = {},
        };
    }

    schema::AccessStatus ScenePropertyAccessContext::commit(World &world) {
        if (!core::ok(status_)) {
            return status_;
        }

        if (registry_ == nullptr || entry_ == nullptr || entry_->ops.commit_draft == nullptr) {
            return missingComponentDraftOpsStatus();
        }

        schema::AccessStatus const can_write =
            validationStatus(validateCanEditComponent(world, entity_, *registry_, entry_->schema.contract.id));
        if (!core::ok(can_write)) {
            return can_write;
        }

        return entry_->ops.commit_draft(world, entity_, draft_);
    }

    SceneComponentKind ScenePropertyAccessContext::kind() const noexcept {
        if (entry_ == nullptr) {
            return SceneComponentKind::Identity;
        }
        return entry_->schema.kind;
    }

    std::string_view ScenePropertyAccessContext::componentId() const noexcept {
        if (entry_ == nullptr) {
            return {};
        }
        return entry_->schema.contract.id;
    }

    ValidationStatus validateCanEditSchemaComponent(
        World const                  &world,
        EntityId                      entity,
        std::string_view              component_id,
        SceneComponentRegistry const &registry
    ) {
        if (registry.findBySchemaId(component_id) == nullptr) {
            return core::fail(
                ValidationErrorCode::ComponentSchemaMissing,
                "Scene component schema id was not found."
            );
        }
        return validateCanEditComponent(world, entity, registry, component_id);
    }

} // namespace delta::grfx::scene
