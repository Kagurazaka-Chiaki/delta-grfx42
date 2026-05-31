#include "console/cmd/app_context.hpp"

#include "core/logger.hpp"
#include "engine/sample_scene.hpp"

#include <string>
#include <vector>

#include "console/cmd/command_support.hpp"
#include "feature/camera/world_camera.hpp"
#include "persist/scene/scene_file.hpp"

namespace delta::grfx::console {
    namespace {

        [[nodiscard]] render::RenderDebugOptions defaultAppRenderDebugOptions() noexcept {
            render::RenderDebugOptions options;
            options.static_mesh_shader = render::StaticMeshShaderVariant::Pbr;
            return options;
        }

        [[nodiscard]] bool parsePositiveInt(std::string const &text, int &value) {
            if (text.empty()) {
                return false;
            }

            int result = 0;
            for (char const ch: text) {
                if (ch < '0' || ch > '9') {
                    return false;
                }
                result = result * 10 + (ch - '0');
            }
            if (result <= 0) {
                return false;
            }

            value = result;
            return true;
        }

        [[nodiscard]] bool parseShaderToolchain(std::string const &text, shader::ShaderToolchain &toolchain) {
            if (text == "glsl") {
                toolchain = shader::ShaderToolchain::Glsl;
                return true;
            }
            if (text == "slang") {
                toolchain = shader::ShaderToolchain::Slang;
                return true;
            }
            return false;
        }

        [[nodiscard]] bool parseStaticMeshShader(
            std::string const               &text,
            render::StaticMeshShaderVariant &shader
        ) {
            if (text == "primitive") {
                shader = render::StaticMeshShaderVariant::Primitive;
                return true;
            }
            if (text == "flat-lit") {
                shader = render::StaticMeshShaderVariant::FlatLit;
                return true;
            }
            if (text == "pbr") {
                shader = render::StaticMeshShaderVariant::Pbr;
                return true;
            }
            if (text == "debug-normal-color") {
                shader = render::StaticMeshShaderVariant::DebugNormalColor;
                return true;
            }
            return false;
        }

        [[nodiscard]] bool parsePbrDebugMode(std::string const &text, render::PbrDebugMode &mode) {
            if (text == "final") {
                mode = render::PbrDebugMode::Final;
                return true;
            }
            if (text == "direct-specular" || text == "direct_specular") {
                mode = render::PbrDebugMode::DirectSpecular;
                return true;
            }
            if (text == "diffuse-ibl" || text == "diffuse_ibl") {
                mode = render::PbrDebugMode::DiffuseIbl;
                return true;
            }
            if (text == "prefiltered-specular" || text == "prefiltered_specular") {
                mode = render::PbrDebugMode::PrefilteredSpecular;
                return true;
            }
            if (text == "specular-brdf" || text == "specular_brdf") {
                mode = render::PbrDebugMode::SpecularBrdf;
                return true;
            }
            if (text == "specular-ibl" || text == "specular_ibl") {
                mode = render::PbrDebugMode::SpecularIbl;
                return true;
            }
            if (text == "prefiltered-specular-f0" || text == "prefiltered_specular_f0") {
                mode = render::PbrDebugMode::PrefilteredSpecularF0;
                return true;
            }
            if (text == "specular-weight" || text == "specular_weight") {
                mode = render::PbrDebugMode::SpecularWeight;
                return true;
            }
            if (text == "f0") {
                mode = render::PbrDebugMode::F0;
                return true;
            }
            if (text == "metallic-roughness" || text == "metallic_roughness") {
                mode = render::PbrDebugMode::MetallicRoughness;
                return true;
            }
            return false;
        }

        [[nodiscard]] bool parseRaster(std::string const &text, render::StaticMeshRasterMode &mode) {
            if (text == "solid") {
                mode = render::StaticMeshRasterMode::Solid;
                return true;
            }
            if (text == "wireframe") {
                mode = render::StaticMeshRasterMode::Wireframe;
                return true;
            }
            return false;
        }

        [[nodiscard]] bool parseViewDebug(std::string const &text, render::ViewDebugMode &mode) {
            if (text == "scene-camera") {
                mode = render::ViewDebugMode::SceneCamera;
                return true;
            }
            if (text == "fixed-translate") {
                mode = render::ViewDebugMode::FixedTranslate;
                return true;
            }
            return false;
        }

        [[nodiscard]] bool parseProjectionDebug(std::string const &text, render::ProjectionDebugMode &mode) {
            if (text == "scene-camera") {
                mode = render::ProjectionDebugMode::SceneCamera;
                return true;
            }
            if (text == "orthographic") {
                mode = render::ProjectionDebugMode::Orthographic;
                return true;
            }
            if (text == "identity") {
                mode = render::ProjectionDebugMode::Identity;
                return true;
            }
            return false;
        }

        [[nodiscard]] bool parseOverlays(std::string const &text, render::RenderOverlayOptions &overlays) {
            render::RenderOverlayOptions parsed;
            if (text == "none") {
                overlays = parsed;
                return true;
            }
            if (text == "all") {
                parsed.show_world_axes  = true;
                parsed.show_ground_grid = true;
                overlays                = parsed;
                return true;
            }

            std::size_t begin = 0;
            while (begin <= text.size()) {
                std::size_t const end   = text.find(',', begin);
                std::string const token = text.substr(begin, end == std::string::npos ? std::string::npos : end - begin);
                if (token == "axes") {
                    parsed.show_world_axes = true;
                } else if (token == "grid") {
                    parsed.show_ground_grid = true;
                } else {
                    return false;
                }
                if (end == std::string::npos) {
                    break;
                }
                begin = end + 1;
            }

            overlays = parsed;
            return true;
        }

        [[nodiscard]] bool parseBool(std::string const &text, bool &value) {
            if (text == "true" || text == "1" || text == "yes" || text == "on") {
                value = true;
                return true;
            }
            if (text == "false" || text == "0" || text == "no" || text == "off") {
                value = false;
                return true;
            }
            return false;
        }

    } // namespace

    AppCommandOptions::AppCommandOptions()
        : debug(defaultAppRenderDebugOptions()) {
    }

    CommandResult parseAppOptions(
        CommandInvocation const &invocation,
        AppCommandOptions       &options,
        bool                     include_render_shot_paths
    ) {
        if (std::string const *width = optionValue(invocation, "width");
            width != nullptr && !parsePositiveInt(*width, options.width)) {
            return failureResult(2, "Invalid --width value.", "schema");
        }
        if (std::string const *height = optionValue(invocation, "height");
            height != nullptr && !parsePositiveInt(*height, options.height)) {
            return failureResult(2, "Invalid --height value.", "schema");
        }
        if (std::string const *toolchain = optionValue(invocation, "shader-toolchain");
            toolchain != nullptr && !parseShaderToolchain(*toolchain, options.shader_toolchain)) {
            return failureResult(2, "Invalid --shader-toolchain value. Expected glsl or slang.", "schema");
        }
        if (std::string const *frames = optionValue(invocation, "frames");
            frames != nullptr && !parsePositiveInt(*frames, options.frames)) {
            return failureResult(2, "Invalid --frames value.", "schema");
        }
        if (std::string const *present = optionValue(invocation, "present");
            present != nullptr && !parseBool(*present, options.present)) {
            return failureResult(2, "Invalid --present value. Expected true or false.", "schema");
        }
        if (std::string const *overlays = optionValue(invocation, "overlays");
            overlays != nullptr && !parseOverlays(*overlays, options.overlays)) {
            return failureResult(2, "Invalid --overlays value. Expected none, axes, grid, axes,grid, or all.", "schema");
        }
        if (std::string const *static_mesh_shader = optionValue(invocation, "static-mesh-shader");
            static_mesh_shader != nullptr && !parseStaticMeshShader(*static_mesh_shader, options.debug.static_mesh_shader)) {
            return failureResult(
                2,
                "Invalid --static-mesh-shader value. Expected primitive, flat-lit, pbr, or debug-normal-color.",
                "schema"
            );
        }
        if (std::string const *pbr_debug = optionValue(invocation, "pbr-debug");
            pbr_debug != nullptr && !parsePbrDebugMode(*pbr_debug, options.debug.pbr_debug_mode)) {
            return failureResult(
                2,
                "Invalid --pbr-debug value. Expected final, direct-specular, diffuse-ibl, prefiltered-specular, specular-brdf, specular-ibl, prefiltered-specular-f0, specular-weight, f0, or metallic-roughness.",
                "schema"
            );
        }
        if (std::string const *raster = optionValue(invocation, "raster");
            raster != nullptr && !parseRaster(*raster, options.debug.static_mesh_raster)) {
            return failureResult(2, "Invalid --raster value. Expected solid or wireframe.", "schema");
        }
        if (std::string const *view_debug = optionValue(invocation, "view-debug");
            view_debug != nullptr && !parseViewDebug(*view_debug, options.debug.view)) {
            return failureResult(2, "Invalid --view-debug value. Expected scene-camera or fixed-translate.", "schema");
        }
        if (std::string const *projection_debug = optionValue(invocation, "projection-debug");
            projection_debug != nullptr && !parseProjectionDebug(*projection_debug, options.debug.projection)) {
            return failureResult(
                2,
                "Invalid --projection-debug value. Expected scene-camera, orthographic, or identity.",
                "schema"
            );
        }

        if (include_render_shot_paths) {
            if (std::string const *capture = optionValue(invocation, "capture"); capture != nullptr) {
                std::vector<std::string> const capture_exclusive_options{
                    "scene",
                    "width",
                    "height",
                    "frames",
                    "asset",
                    "environment",
                    "output",
                    "capture-output",
                    "shader-toolchain",
                    "overlays",
                    "static-mesh-shader",
                    "pbr-debug",
                    "raster",
                    "view-debug",
                    "projection-debug",
                };
                for (std::string const &name: capture_exclusive_options) {
                    if (hasOption(invocation, name)) {
                        return failureResult(2, "--capture cannot be combined with --" + name + ".", "schema");
                    }
                }

                options.capture_path = *capture;
                core::Result<persist::capture::CaptureAsset> const asset =
                    persist::capture::loadCaptureFile(options.capture_path);
                if (!core::ok(asset)) {
                    return failureResult(1, "capture load failed: " + asset.error().message, "io");
                }

                options.capture_asset    = *asset;
                options.width            = asset->render_shot.width;
                options.height           = asset->render_shot.height;
                options.frames           = asset->render_shot.frames;
                options.shader_toolchain = asset->render_shot.shader_toolchain;
                options.output_path      = asset->render_shot.output_path;
                options.debug            = asset->render_shot.debug;
                options.overlays         = asset->render_shot.overlays;
                return {};
            }
            if (std::string const *output = optionValue(invocation, "output"); output != nullptr) {
                options.output_path = *output;
            }
            if (std::string const *capture_output = optionValue(invocation, "capture-output"); capture_output != nullptr) {
                options.capture_output_path = *capture_output;
            }
        }
        if (std::string const *scene = optionValue(invocation, "scene"); scene != nullptr) {
            options.scene_path = *scene;
        }
        if (std::string const *asset = optionValue(invocation, "asset"); asset != nullptr) {
            options.asset_uri = *asset;
        }
        if (std::string const *environment = optionValue(invocation, "environment"); environment != nullptr) {
            options.environment_uri = *environment;
        }
        if (!options.asset_uri.empty() && !options.scene_path.empty()) {
            return failureResult(2, "--asset cannot be combined with --scene.", "schema");
        }
        if (!options.environment_uri.empty() && !options.scene_path.empty()) {
            return failureResult(2, "--environment cannot be combined with --scene.", "schema");
        }

        return {};
    }

    AppConfig buildAppConfig(AppCommandOptions const &options, bool enable_editor) {
        AppConfig config{};
        config.app_name                = options.scene_path.empty() && !options.capture_asset.has_value()
                                           ? (options.asset_uri.empty() ? std::string{defaultSampleSceneAppName()} : options.asset_uri)
                                           : "delta-grfx02";
        config.window.width            = options.width;
        config.window.height           = options.height;
        config.render.shader_toolchain = options.shader_toolchain;
        config.render.debug            = options.debug;
        config.render.overlay          = options.overlays;

        if (!enable_editor) {
            config.enable_editor            = false;
            config.runtime_viewport.enabled = true;
            config.runtime_viewport.present = options.present;
            config.runtime_viewport.name    = std::string{kRenderShotTarget};
            config.runtime_viewport.width   = options.width;
            config.runtime_viewport.height  = options.height;
        }
        return config;
    }

    core::Status populateConfiguredScene(Application &app, AppCommandOptions const &options) {
        if (options.capture_asset.has_value()) {
            core::Status status =
                persist::scene::applySceneAsset(app.world(), options.capture_asset->scene);
            if (!core::ok(status)) {
                return core::fail(status.error().code, "Capture scene apply failed: " + status.error().message);
            }
            (void) scene::ensureMainCamera(app.world());
            DELTA_GRFX_LOG_INFO("Loaded capture scene: {}", options.capture_path.string());
            return {};
        }

        if (options.scene_path.empty()) {
            float const preview_aspect_ratio =
                static_cast<float>(options.width) / static_cast<float>(options.height);
            if (!options.asset_uri.empty()) {
                return populateSampleScene(app, options.asset_uri, preview_aspect_ratio, options.environment_uri);
            }
            return populateDefaultSampleScene(app, preview_aspect_ratio, options.environment_uri);
        }

        core::Status status = persist::scene::loadSceneFile(app.world(), options.scene_path);
        if (!core::ok(status)) {
            return core::fail(status.error().code, "Scene load failed: " + status.error().message);
        }
        (void) scene::ensureMainCamera(app.world());
        DELTA_GRFX_LOG_INFO("Loaded scene json: {}", options.scene_path.string());
        return {};
    }

} // namespace delta::grfx::console
