#ifndef DELTA_GRFX_PERSIST_SCENE_SCENE_CODEC_HPP
#define DELTA_GRFX_PERSIST_SCENE_SCENE_CODEC_HPP

#include "core/result.hpp"

#include "io/json.hpp"
#include "persist/scene/scene_asset.hpp"

namespace delta::grfx::persist::scene {

    [[nodiscard]] core::Result<SceneAsset>      sceneAssetFromJson(io::json::Value const &value);
    [[nodiscard]] core::Result<io::json::Value> sceneAssetToJson(SceneAsset const &asset);

} // namespace delta::grfx::persist::scene

#endif // DELTA_GRFX_PERSIST_SCENE_SCENE_CODEC_HPP
