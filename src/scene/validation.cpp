#include "scene/validation.hpp"

#include "scene/component/registry.hpp"
#include "scene/world.hpp"

#include <string>

namespace delta::grfx::scene {
    ValidationStatus validateEntityAlive(World const &world, EntityId entity) {
        if (world.isAlive(entity)) {
            return core::success<ValidationErrorCode>();
        }

        return core::fail(ValidationErrorCode::EntityNotAlive, "Entity is not alive.");
    }

    namespace {

        [[nodiscard]] ValidationStatus validateHasComponentEntry(
            World const                       &world,
            EntityId                           entity,
            SceneComponentRegistryEntry const &entry
        ) {
            if (hasSceneComponent(world, entity, entry)) {
                return core::success<ValidationErrorCode>();
            }

            return core::fail(
                ValidationErrorCode::ComponentMissing,
                std::string{entry.schema.contract.label} + " component is missing."
            );
        }

        [[nodiscard]] ValidationStatus validateCanEditComponentEntry(
            World const                       &world,
            EntityId                           entity,
            SceneComponentRegistryEntry const &entry
        ) {
            ValidationStatus const has_component = validateHasComponentEntry(world, entity, entry);
            if (!core::ok(has_component)) {
                return has_component;
            }

            if (!entry.schema.editable) {
                return core::fail(
                    ValidationErrorCode::ComponentReadonly,
                    std::string{entry.schema.contract.label} + " component is not editable."
                );
            }

            return core::success<ValidationErrorCode>();
        }

        [[nodiscard]] ValidationStatus validateHasResolvedComponentEntry(
            World const                       &world,
            EntityId                           entity,
            SceneComponentRegistryEntry const *entry
        ) {
            ValidationStatus const alive = validateEntityAlive(world, entity);
            if (!core::ok(alive)) {
                return alive;
            }

            if (entry == nullptr) {
                return core::fail(ValidationErrorCode::ComponentSchemaMissing, "Component registry entry is missing.");
            }

            return validateHasComponentEntry(world, entity, *entry);
        }

        [[nodiscard]] ValidationStatus validateCanEditResolvedComponentEntry(
            World const                       &world,
            EntityId                           entity,
            SceneComponentRegistryEntry const *entry
        ) {
            ValidationStatus const alive = validateEntityAlive(world, entity);
            if (!core::ok(alive)) {
                return alive;
            }

            if (entry == nullptr) {
                return core::fail(ValidationErrorCode::ComponentSchemaMissing, "Component registry entry is missing.");
            }

            return validateCanEditComponentEntry(world, entity, *entry);
        }

    } // namespace

    ValidationStatus validateHasComponent(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        SceneComponentKind            kind
    ) {
        return validateHasResolvedComponentEntry(world, entity, registry.find(kind));
    }

    ValidationStatus validateHasComponent(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        std::string_view              component_id
    ) {
        return validateHasResolvedComponentEntry(world, entity, registry.findBySchemaId(component_id));
    }

    ValidationStatus validateCanEditComponent(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        SceneComponentKind            kind
    ) {
        return validateCanEditResolvedComponentEntry(world, entity, registry.find(kind));
    }

    ValidationStatus validateCanEditComponent(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        std::string_view              component_id
    ) {
        return validateCanEditResolvedComponentEntry(world, entity, registry.findBySchemaId(component_id));
    }

} // namespace delta::grfx::scene
