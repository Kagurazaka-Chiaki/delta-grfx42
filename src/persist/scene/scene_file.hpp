#ifndef DELTA_GRFX_PERSIST_SCENE_SCENE_FILE_HPP
#define DELTA_GRFX_PERSIST_SCENE_SCENE_FILE_HPP

#include "core/result.hpp"
#include "scene/world.hpp"

#include <filesystem>

#include "persist/scene/scene_asset.hpp"

namespace delta::grfx::persist::scene {
    class SceneComponentCodecRegistry;

    struct SceneLoadOptions {};

    struct SceneSaveOptions {
        int json_indent = 2;
    };

    [[nodiscard]] core::Result<SceneAsset> readSceneAsset(std::filesystem::path const &path);
    [[nodiscard]] core::Status             writeSceneAsset(
        std::filesystem::path const &path,
        SceneAsset const            &asset,
        SceneSaveOptions             options = {}
    );
    [[nodiscard]] core::Status applySceneAsset(
        grfx::scene::World &world,
        SceneAsset const   &asset,
        SceneLoadOptions    options = {}
    );
    [[nodiscard]] core::Status applySceneAsset(
        grfx::scene::World                &world,
        SceneAsset const                  &asset,
        SceneComponentCodecRegistry const &registry,
        SceneLoadOptions                   options = {}
    );
    [[nodiscard]] core::Result<SceneAsset> captureSceneAsset(grfx::scene::World const &world);
    [[nodiscard]] core::Result<SceneAsset> captureSceneAsset(
        grfx::scene::World const          &world,
        SceneComponentCodecRegistry const &registry
    );

    [[nodiscard]] core::Status loadSceneFile(
        grfx::scene::World          &world,
        std::filesystem::path const &path,
        SceneLoadOptions             options = {}
    );
    [[nodiscard]] core::Status saveSceneFile(
        grfx::scene::World const    &world,
        std::filesystem::path const &path,
        SceneSaveOptions             options = {}
    );

} // namespace delta::grfx::persist::scene

#endif // DELTA_GRFX_PERSIST_SCENE_SCENE_FILE_HPP
