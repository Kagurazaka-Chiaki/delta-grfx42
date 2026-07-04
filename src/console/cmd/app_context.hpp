#ifndef DELTA_GRFX_CONSOLE_CMD_APP_CONTEXT_HPP
#define DELTA_GRFX_CONSOLE_CMD_APP_CONTEXT_HPP

#include "core/result.hpp"
#include "engine/application.hpp"
#include "render/core/debug_options.hpp"
#include "render/debug/debug_texture_view_request.hpp"
#include "shader/source.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "console/core/invocation.hpp"
#include "console/core/result.hpp"
#include "persist/capture/capture_file.hpp"

namespace delta::grfx::console {

    inline constexpr std::string_view kRenderShotTarget = "RenderShot";

    struct AppCommandOptions {
        int                                            width       = 1280;
        int                                            height      = 720;
        int                                            frames      = 3;
        bool                                           present     = false;
        std::filesystem::path                          output_path = "build/goal/frame.png";
        std::filesystem::path                          capture_output_path;
        std::filesystem::path                          scene_path;
        std::filesystem::path                          capture_path;
        std::string                                    asset_uri;
        std::string                                    environment_uri;
        std::optional<persist::capture::CaptureAsset>  capture_asset;
        shader::ShaderToolchain                        shader_toolchain = shader::ShaderToolchain::Glsl;
        render::RenderDebugOptions                     debug;
        render::RenderOverlayOptions                   overlays{};
        std::optional<render::DebugTextureViewRequest> debug_texture_view_request;

        AppCommandOptions();
    };

    [[nodiscard]] CommandReport parseAppOptions(
        CommandInvocation const &invocation,
        AppCommandOptions       &options,
        bool                     include_render_shot_paths
    );

    [[nodiscard]] AppConfig buildAppConfig(AppCommandOptions const &options, bool enable_editor);

    [[nodiscard]] core::Status populateConfiguredScene(Application &app, AppCommandOptions const &options);

} // namespace delta::grfx::console

#endif // DELTA_GRFX_CONSOLE_CMD_APP_CONTEXT_HPP
