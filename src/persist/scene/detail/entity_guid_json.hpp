#ifndef DELTA_GRFX_PERSIST_SCENE_DETAIL_ENTITY_GUID_JSON_HPP
#define DELTA_GRFX_PERSIST_SCENE_DETAIL_ENTITY_GUID_JSON_HPP

#include "core/result.hpp"
#include "scene/entity.hpp"
#include "scene/entity_guid_format.hpp"

#include <string>
#include <string_view>

#include "io/json.hpp"

namespace delta::grfx::persist::scene {

    using EntityGuidHash = grfx::scene::SceneEntityGuidHash;

    [[nodiscard]] core::Status readEntityGuid(
        io::json::Value const   &value,
        std::string_view         context,
        grfx::scene::EntityGuid &guid
    );
    [[nodiscard]] std::string entityGuidString(grfx::scene::EntityGuid guid);

} // namespace delta::grfx::persist::scene

#endif // DELTA_GRFX_PERSIST_SCENE_DETAIL_ENTITY_GUID_JSON_HPP
