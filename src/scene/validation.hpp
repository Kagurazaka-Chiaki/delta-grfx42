#ifndef DELTA_GRFX_SCENE_VALIDATION_HPP
#define DELTA_GRFX_SCENE_VALIDATION_HPP

#include "core/result.hpp"
#include "scene/entity.hpp"
#include "scene/schema.hpp"

#include <string_view>

namespace delta::grfx::scene {

    class World;
    class SceneComponentRegistry;

    enum class ValidationErrorCode {
        Unknown,
        EntityNotAlive,
        ComponentMissing,
        ComponentSchemaMissing,
        ComponentReadonly,
        HierarchyParentInvalid,
        HierarchyCycle,
        HierarchyTransformInvalid,
    };

    using ValidationStatus = core::BasicStatus<ValidationErrorCode>;

    [[nodiscard]] ValidationStatus validateEntityAlive(World const &world, EntityId entity);
    [[nodiscard]] ValidationStatus validateHasComponent(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        SceneComponentKind            kind
    );
    [[nodiscard]] ValidationStatus validateHasComponent(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        std::string_view              component_id
    );
    [[nodiscard]] ValidationStatus validateCanEditComponent(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        SceneComponentKind            kind
    );
    [[nodiscard]] ValidationStatus validateCanEditComponent(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        std::string_view              component_id
    );

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_VALIDATION_HPP
