#ifndef DELTA_GRFX_SCENE_ENTITY_GUID_FORMAT_HPP
#define DELTA_GRFX_SCENE_ENTITY_GUID_FORMAT_HPP

#include "core/result.hpp"
#include "scene/entity.hpp"

#include <cstddef>
#include <string>
#include <string_view>

namespace delta::grfx::scene {

    struct SceneEntityGuidHash {
        [[nodiscard]] std::size_t operator()(EntityGuid guid) const noexcept;
    };

    [[nodiscard]] core::Result<EntityGuid> parseEntityGuidString(std::string_view text);
    [[nodiscard]] std::string              entityGuidString(EntityGuid guid);

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_ENTITY_GUID_FORMAT_HPP
