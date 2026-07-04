#ifndef DELTA_GRFX_SCENE_WORLD_SETTINGS_HPP
#define DELTA_GRFX_SCENE_WORLD_SETTINGS_HPP

#include "math/vector.hpp"

#include "coordinate/space.hpp"

namespace delta::grfx::scene {

    struct WorldSettings {
        coordinate::WorldSpaceId world    = coordinate::WorldSpaceId::DefaultWorld;
        math::Vec3               world_up = coordinate::defaultWorldUp();
    };

    [[nodiscard]] constexpr WorldSettings worldSettingsForSpace(coordinate::WorldSpaceId world) noexcept {
        return WorldSettings{
            .world    = world,
            .world_up = coordinate::worldUp(coordinate::worldSpaceConvention(world)),
        };
    }

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_WORLD_SETTINGS_HPP
