#ifndef DELTA_GRFX_SCENE_ENTITY_REF_HPP
#define DELTA_GRFX_SCENE_ENTITY_REF_HPP

#include "core/result.hpp"
#include "scene/entity.hpp"

#include <string>
#include <string_view>

namespace delta::grfx::scene {

    class World;

    [[nodiscard]] core::Result<EntityId> resolveEntityRef(World const &world, std::string_view ref);
    [[nodiscard]] std::string            entityRefLabel(World const &world, EntityId entity);

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_ENTITY_REF_HPP
