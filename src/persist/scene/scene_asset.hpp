#ifndef DELTA_GRFX_PERSIST_SCENE_SCENE_ASSET_HPP
#define DELTA_GRFX_PERSIST_SCENE_SCENE_ASSET_HPP

#include "scene/entity.hpp"
#include "scene/world_settings.hpp"

#include <string>
#include <vector>

#include "io/json.hpp"

namespace delta::grfx::persist::scene {

    struct SceneComponentAsset {
        std::string     component_id;
        io::json::Value data;
    };

    struct SceneEntityAsset {
        grfx::scene::EntityGuid          guid;
        std::string                      name;
        std::string                      stable_path;
        std::vector<SceneComponentAsset> components;
    };

    struct SceneAsset {
        grfx::scene::WorldSettings    settings;
        std::vector<SceneEntityAsset> entities;
    };

} // namespace delta::grfx::persist::scene

#endif // DELTA_GRFX_PERSIST_SCENE_SCENE_ASSET_HPP
