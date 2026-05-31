#ifndef DELTA_GRFX_EDITOR_EDITOR_SELECTION_HPP
#define DELTA_GRFX_EDITOR_EDITOR_SELECTION_HPP

#include "command/core/context.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <string>

namespace delta::grfx::editor {

    using EditorSelection = command::SelectionState;

    inline void clearSelection(EditorSelection &selection) noexcept {
        selection.entity = {};
    }

    [[nodiscard]] inline bool validateSelection(EditorSelection &selection, scene::World const &world) noexcept {
        if (!selection.hasSelection()) {
            return false;
        }

        if (world.isAlive(selection.entity)) {
            return true;
        }

        clearSelection(selection);
        return false;
    }

    [[nodiscard]] inline std::string entityDisplayName(scene::World const &world, scene::EntityId entity) {
        if (world.hasComponent<delta::grfx::scene::IdentityComponent>(entity) && !world.component<delta::grfx::scene::IdentityComponent>(entity).name.empty()) {
            return world.component<delta::grfx::scene::IdentityComponent>(entity).name;
        }

        return "Entity " + std::to_string(entity.index) + ":" + std::to_string(entity.generation);
    }

} // namespace delta::grfx::editor

#endif // DELTA_GRFX_EDITOR_EDITOR_SELECTION_HPP
