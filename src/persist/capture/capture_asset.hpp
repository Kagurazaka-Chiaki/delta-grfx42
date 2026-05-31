#ifndef DELTA_GRFX_PERSIST_CAPTURE_CAPTURE_ASSET_HPP
#define DELTA_GRFX_PERSIST_CAPTURE_CAPTURE_ASSET_HPP

#include "render/core/debug_options.hpp"
#include "shader/source.hpp"

#include <filesystem>
#include <optional>
#include <string>

#include "persist/scene/scene_asset.hpp"

namespace delta::grfx::persist::capture {

    [[nodiscard]] inline render::RenderDebugOptions defaultRenderShotDebugOptions() noexcept {
        render::RenderDebugOptions options;
        options.static_mesh_shader = render::StaticMeshShaderVariant::Pbr;
        return options;
    }

    struct RenderShotRequest {
        int                          width            = 640;
        int                          height           = 360;
        int                          frames           = 3;
        shader::ShaderToolchain      shader_toolchain = shader::ShaderToolchain::Glsl;
        std::filesystem::path        output_path      = "build/goal/frame.png";
        render::RenderDebugOptions   debug            = defaultRenderShotDebugOptions();
        render::RenderOverlayOptions overlays{};
    };

    struct RenderShotResult {
        int                          frame  = 0;
        int                          width  = 0;
        int                          height = 0;
        std::filesystem::path        screenshot_path;
        std::string                  app_name;
        std::string                  viewport_name;
        shader::ShaderToolchain      shader_toolchain = shader::ShaderToolchain::Glsl;
        render::RenderDebugOptions   debug;
        render::RenderOverlayOptions overlays;
        std::string                  asset;
        std::string                  scene_source;
    };

    struct CaptureAsset {
        persist::scene::SceneAsset      scene;
        RenderShotRequest               render_shot;
        std::optional<RenderShotResult> result;
    };

} // namespace delta::grfx::persist::capture

#endif // DELTA_GRFX_PERSIST_CAPTURE_CAPTURE_ASSET_HPP
