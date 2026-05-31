#ifndef DELTA_GRFX_COMMAND_SCENE_COMPONENT_PROPERTY_COMMAND_HPP
#define DELTA_GRFX_COMMAND_SCENE_COMPONENT_PROPERTY_COMMAND_HPP

#include "command/core/context.hpp"
#include "scene/component/registry.hpp"
#include "scene/entity.hpp"
#include "scene/validation.hpp"
#include "scene/world.hpp"

#include <functional>
#include <string_view>

namespace delta::grfx::command {

    using SceneComponentEditValidator = std::function<scene::ValidationStatus(CommandContext const &)>;

    [[nodiscard]] inline SceneComponentEditValidator sceneComponentEditValidator(
        scene::EntityId                      entity,
        scene::SceneComponentRegistry const &registry,
        scene::SceneComponentKind            kind
    ) {
        return [entity, &registry, kind](CommandContext const &context) {
            return scene::validateCanEditComponent(context.world, entity, registry, kind);
        };
    }

    [[nodiscard]] inline SceneComponentEditValidator sceneComponentEditValidatorForSchemaId(
        scene::EntityId                      entity,
        scene::SceneComponentRegistry const &registry,
        std::string_view                     component_id
    ) {
        return [entity, &registry, component_id](CommandContext const &context) {
            return scene::validateCanEditComponent(context.world, entity, registry, component_id);
        };
    }

} // namespace delta::grfx::command

#endif // DELTA_GRFX_COMMAND_SCENE_COMPONENT_PROPERTY_COMMAND_HPP
