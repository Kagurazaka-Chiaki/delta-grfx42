#include "console/cmd/render_shot.hpp"

#include "core/result.hpp"
#include "engine/application.hpp"
#include "engine/sample_scene.hpp"
#include "render/server/viewport_render_target.hpp"

#include <span>
#include <string>
#include <vector>

#include "console/cmd/app_context.hpp"
#include "console/cmd/command_support.hpp"
#include "console/core/invocation.hpp"
#include "console/core/result.hpp"
#include "console/core/spec.hpp"
#include "persist/capture/capture_file.hpp"
#include "persist/capture/image_writer.hpp"
#include "persist/scene/scene_file.hpp"

namespace delta::grfx::console {
    namespace {

        [[nodiscard]] bool hasSceneInput(AppCommandOptions const &options) noexcept {
            return !options.scene_path.empty() || options.capture_asset.has_value();
        }

        [[nodiscard]] std::string sampleAssetUri(AppCommandOptions const &options) {
            return options.asset_uri.empty() ? std::string{defaultSampleSceneAssetUri()} : options.asset_uri;
        }

        [[nodiscard]] std::string renderShotAppName(AppCommandOptions const &options) {
            return options.scene_path.empty() && !options.capture_asset.has_value()
                     ? sampleAssetUri(options)
                     : "delta-grfx02";
        }

        [[nodiscard]] std::string renderShotSceneSource(AppCommandOptions const &options) {
            if (options.capture_asset.has_value()) {
                return options.capture_path.generic_string();
            }
            if (!options.scene_path.empty()) {
                return options.scene_path.generic_string();
            }
            return {};
        }

        [[nodiscard]] persist::capture::RenderShotRequest renderShotRequestFrom(
            AppCommandOptions const &options
        ) {
            return persist::capture::RenderShotRequest{
                .width            = options.width,
                .height           = options.height,
                .frames           = options.frames,
                .shader_toolchain = options.shader_toolchain,
                .output_path      = options.output_path,
                .debug            = options.debug,
                .overlays         = options.overlays,
            };
        }

        [[nodiscard]] persist::capture::RenderShotReport renderShotReportFrom(
            AppCommandOptions const            &options,
            render::RenderTargetReadback const &readback,
            render::RenderDebugOptions const   &debug,
            render::RenderOverlayOptions const &overlays
        ) {
            return persist::capture::RenderShotReport{
                .frame            = options.frames,
                .width            = readback.extent.width,
                .height           = readback.extent.height,
                .screenshot_path  = options.output_path,
                .app_name         = renderShotAppName(options),
                .viewport_name    = std::string{kRenderShotTarget},
                .shader_toolchain = options.shader_toolchain,
                .debug            = debug,
                .overlays         = overlays,
                .asset            = hasSceneInput(options) ? std::string{} : sampleAssetUri(options),
                .scene_source     = renderShotSceneSource(options),
            };
        }

        [[nodiscard]] CommandReport runRenderShot(AppCommandOptions const &options) {
            AppConfig config      = buildAppConfig(options, false);
            config.window.visible = false;
            config.window.focused = false;
            Application app{config};

            core::Status status = app.initialize();
            if (!core::ok(status)) {
                return failureReport(1, "startup failed: " + status.error().message, "runtime");
            }
            app.render().setDebugTextureViewRequest(options.debug_texture_view_request);

            status = populateConfiguredScene(app, options);
            if (!core::ok(status)) {
                return failureReport(1, status.error().message, "runtime");
            }

            for (int frame = 0; frame < options.frames && app.isRunning(); ++frame) {
                app.tick();
            }

            core::Result<render::RenderTargetReadback> const readback =
                app.render().readViewportColorRgba8(kRenderShotTarget.data());
            if (!core::ok(readback)) {
                return failureReport(1, "screenshot failed: " + readback.error().message, "runtime");
            }

            status = persist::capture::writePng(
                options.output_path,
                persist::capture::Rgba8ImageWriteDesc{
                    .width        = readback->extent.width,
                    .height       = readback->extent.height,
                    .encoding     = readback->encoding,
                    .pixels_rgba8 = std::span<core::u8 const>{
                                                              readback->pixels_rgba8.data(),
                                                              readback->pixels_rgba8.size(),
                                                              },
            }
            );
            if (!core::ok(status)) {
                return failureReport(1, status.error().message, "io");
            }

            persist::capture::RenderShotReport const shot_result =
                renderShotReportFrom(options, *readback, app.render().debugOptions(), app.render().overlayOptions());

            if (options.capture_asset.has_value()) {
                persist::capture::CaptureAsset updated_capture = *options.capture_asset;
                updated_capture.result                         = shot_result;
                status                                         = persist::capture::saveCaptureFile(options.capture_path, updated_capture);
                if (!core::ok(status)) {
                    return failureReport(1, status.error().message, "io");
                }
            } else if (!options.capture_output_path.empty()) {
                core::Result<persist::scene::SceneAsset> scene_asset =
                    persist::scene::captureSceneAsset(app.world());
                if (!core::ok(scene_asset)) {
                    return failureReport(1, "capture scene failed: " + scene_asset.error().message, "runtime");
                }
                persist::capture::CaptureAsset capture_asset{
                    .scene       = std::move(*scene_asset),
                    .render_shot = renderShotRequestFrom(options),
                    .result      = shot_result,
                };
                status = persist::capture::saveCaptureFile(options.capture_output_path, capture_asset);
                if (!core::ok(status)) {
                    return failureReport(1, status.error().message, "io");
                }
            }

            app.shutdown();

            CommandReport result;
            result.stdout_lines.push_back("render-shot screenshot: " + options.output_path.string());
            result.artifacts["screenshot"] = options.output_path.string();
            if (options.capture_asset.has_value()) {
                result.stdout_lines.push_back("render-shot capture: " + options.capture_path.string());
                result.artifacts["capture"] = options.capture_path.string();
            } else if (!options.capture_output_path.empty()) {
                result.stdout_lines.push_back("render-shot capture: " + options.capture_output_path.string());
                result.artifacts["capture"] = options.capture_output_path.string();
            }
            result.error_category = "ok";
            return result;
        }

        [[nodiscard]] CommandReport renderShotCommand(CommandInvocation const &invocation) {
            AppCommandOptions options;
            CommandReport     parse_result = parseAppOptions(invocation, options, true);
            if (!parse_result.succeeded()) {
                return parse_result;
            }
            return runRenderShot(options);
        }

    } // namespace

    void registerRenderShotCommand(ConsoleKernel &kernel) {
        std::vector<std::string> const render_shot_options{
            "width",
            "height",
            "frames",
            "output",
            "capture-output",
            "shader-toolchain",
            "asset",
            "environment",
            "scene",
            "capture",
            "overlays",
            "static-mesh-shader",
            "pbr-debug",
            "ibl-debug",
            "raster",
            "view-debug",
            "projection-debug",
            "ibl-backend",
            "ibl-update",
            "debug-texture",
            "debug-texture-mode",
            "debug-texture-mip",
            "debug-texture-face",
        };

        kernel.registerCommand(
            CommandSpec{
                .name                = "render-shot",
                .aliases             = {},
                .help                = "Render a fixed-frame screenshot and optional capture JSON.",
                .allowed_options     = render_shot_options,
                .min_positional_args = 0,
                .max_positional_args = 0,
            },
            renderShotCommand
        );
    }

} // namespace delta::grfx::console
