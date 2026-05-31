#ifndef DELTA_GRFX_ENGINE_SAMPLE_SCENE_HPP
#define DELTA_GRFX_ENGINE_SAMPLE_SCENE_HPP

#include "core/result.hpp"

#include <string_view>

namespace delta::grfx {

    class Application;

    [[nodiscard]] std::string_view defaultSampleSceneAppName() noexcept;
    [[nodiscard]] std::string_view defaultSampleSceneAssetUri() noexcept;
    [[nodiscard]] core::Status     populateSampleScene(
        Application     &app,
        std::string_view asset_uri,
        float            preview_aspect_ratio = 16.0F / 9.0F,
        std::string_view environment_uri      = {}
    );
    [[nodiscard]] core::Status populateDefaultSampleScene(
        Application     &app,
        float            preview_aspect_ratio = 16.0F / 9.0F,
        std::string_view environment_uri      = {}
    );

} // namespace delta::grfx

#endif // DELTA_GRFX_ENGINE_SAMPLE_SCENE_HPP
