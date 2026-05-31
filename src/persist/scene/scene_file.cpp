#include "persist/scene/scene_file.hpp"

#include "core/result.hpp"
#include "scene/world.hpp"

#include <filesystem>

#include "feature/builtin.hpp"
#include "io/json.hpp"
#include "persist/scene/scene_codec.hpp"
#include "persist/scene/scene_world_capture.hpp"
#include "persist/scene/scene_world_loader.hpp"

namespace delta::grfx::persist::scene {
    namespace {

        [[nodiscard]] core::Status requireBuiltinFeatureCatalog() {
            feature::BuiltinFeatureCatalog const &catalog = feature::builtinFeatureCatalog();
            if (!core::ok(catalog.registrationStatus())) {
                return core::fail(catalog.registrationStatus().error());
            }
            return {};
        }

    } // namespace

    core::Result<SceneAsset> readSceneAsset(std::filesystem::path const &path) {
        core::Result<io::json::JsonReader> const reader = io::json::JsonReader::parseObjectFile(path, "Scene");
        if (!core::ok(reader)) {
            return core::fail(reader.error());
        }

        return sceneAssetFromJson(reader->value());
    }

    core::Status writeSceneAsset(
        std::filesystem::path const &path,
        SceneAsset const            &asset,
        SceneSaveOptions             options
    ) {
        core::Result<io::json::Value> const value = sceneAssetToJson(asset);
        if (!core::ok(value)) {
            return core::fail(value.error());
        }
        io::json::JsonWriter writer = io::json::JsonWriter::object();
        writer.value()              = *value;
        return writer.writeFile(path, options.json_indent);
    }

    core::Status loadSceneFile(
        grfx::scene::World          &world,
        std::filesystem::path const &path,
        SceneLoadOptions             options
    ) {
        core::Result<SceneAsset> const asset = readSceneAsset(path);
        if (!core::ok(asset)) {
            return core::fail(asset.error());
        }
        return applySceneAsset(world, *asset, options);
    }

    core::Status applySceneAsset(
        grfx::scene::World &world,
        SceneAsset const   &asset,
        SceneLoadOptions    options
    ) {
        core::Status const status = requireBuiltinFeatureCatalog();
        if (!core::ok(status)) {
            return status;
        }
        return applySceneAsset(world, asset, feature::builtinFeatureCatalog().sceneComponentCodecs(), options);
    }

    core::Status applySceneAsset(
        grfx::scene::World                &world,
        SceneAsset const                  &asset,
        SceneComponentCodecRegistry const &registry,
        SceneLoadOptions                   options
    ) {
        (void) options;
        return applySceneAssetToWorld(world, asset, registry);
    }

    core::Result<SceneAsset> captureSceneAsset(grfx::scene::World const &world) {
        core::Status const status = requireBuiltinFeatureCatalog();
        if (!core::ok(status)) {
            return core::fail(status.error());
        }
        return captureSceneAsset(world, feature::builtinFeatureCatalog().sceneComponentCodecs());
    }

    core::Result<SceneAsset> captureSceneAsset(
        grfx::scene::World const          &world,
        SceneComponentCodecRegistry const &registry
    ) {
        return captureSceneAssetFromWorld(world, registry);
    }

    core::Status saveSceneFile(
        grfx::scene::World const    &world,
        std::filesystem::path const &path,
        SceneSaveOptions             options
    ) {
        core::Result<SceneAsset> const asset = captureSceneAsset(world);
        if (!core::ok(asset)) {
            return core::fail(asset.error());
        }
        return writeSceneAsset(path, *asset, options);
    }

} // namespace delta::grfx::persist::scene
