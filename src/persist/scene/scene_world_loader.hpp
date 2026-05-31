#ifndef DELTA_GRFX_PERSIST_SCENE_SCENE_WORLD_LOADER_HPP
#define DELTA_GRFX_PERSIST_SCENE_SCENE_WORLD_LOADER_HPP

#include "core/result.hpp"

#include "persist/scene/scene_asset.hpp"

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::persist::scene {
    class SceneComponentCodecRegistry;

    [[nodiscard]] core::Status applySceneAssetToWorld(
        grfx::scene::World                &world,
        SceneAsset const                  &asset,
        SceneComponentCodecRegistry const &registry
    );

} // namespace delta::grfx::persist::scene

#endif // DELTA_GRFX_PERSIST_SCENE_SCENE_WORLD_LOADER_HPP
