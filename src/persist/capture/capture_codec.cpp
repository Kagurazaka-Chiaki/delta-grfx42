#include "persist/capture/capture_codec.hpp"

#include "core/result.hpp"
#include "render/core/debug_option_codec.hpp"
#include "render/core/debug_options.hpp"
#include "shader/source.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "io/json.hpp"
#include "persist/scene/scene_codec.hpp"

namespace delta::grfx::persist::capture {
    namespace {

        namespace json_io = delta::grfx::io::json;
        using Json        = json_io::Value;

        constexpr std::string_view kCaptureFormat  = "delta-grfx.capture";
        constexpr int              kCaptureVersion = 2;

        [[nodiscard]] bool parseShaderToolchain(std::string_view text, shader::ShaderToolchain &toolchain) {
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

        [[nodiscard]] std::string_view overlayDepthName(render::DebugOverlayDepthMode mode) noexcept {
            switch (mode) {
                case render::DebugOverlayDepthMode::AlwaysVisible:
                    return "always_visible";
                case render::DebugOverlayDepthMode::DepthTested:
                    return "depth_tested";
            }
            return "unknown";
        }

        [[nodiscard]] bool parseOverlayDepth(std::string_view text, render::DebugOverlayDepthMode &mode) {
            if (text == "always_visible") {
                mode = render::DebugOverlayDepthMode::AlwaysVisible;
                return true;
            }
            if (text == "depth_tested") {
                mode = render::DebugOverlayDepthMode::DepthTested;
                return true;
            }
            return false;
        }

        [[nodiscard]] Json debugOptionsJson(render::RenderDebugOptions const &debug) {
            Json value                  = Json::object();
            value["static_mesh_shader"] = render::staticMeshShaderCaptureName(debug.static_mesh_shader);
            value["pbr_debug"]          = render::pbrDebugCaptureName(debug.pbr_debug_mode);
            value["static_mesh_raster"] = render::staticMeshRasterCaptureName(debug.static_mesh_raster);
            value["view"]               = render::viewDebugCaptureName(debug.view);
            value["projection"]         = render::projectionDebugCaptureName(debug.projection);
            value["ibl_backend"]        = render::iblBackendCaptureName(debug.ibl_backend);
            value["ibl_update"]         = render::iblUpdateCaptureName(debug.ibl_update);
            return value;
        }

        [[nodiscard]] core::Result<render::RenderDebugOptions> parseDebugOptions(
            Json const      &value,
            std::string_view path
        ) {
            json_io::JsonObjectView    debug{value, std::string{path}};
            render::RenderDebugOptions parsed = defaultRenderShotDebugOptions();

            std::string  static_mesh_shader = "pbr";
            core::Status status             = debug.optionalString("static_mesh_shader", static_mesh_shader);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!render::parseStaticMeshShaderCaptureName(static_mesh_shader, parsed.static_mesh_shader)) {
                return core::fail(core::ErrorCode::InvalidArgument, std::string{path} + ".static_mesh_shader is unsupported.");
            }

            std::string pbr_debug = "final";
            status                = debug.optionalString("pbr_debug", pbr_debug);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!render::parsePbrDebugCaptureName(pbr_debug, parsed.pbr_debug_mode)) {
                return core::fail(core::ErrorCode::InvalidArgument, std::string{path} + ".pbr_debug is unsupported.");
            }

            std::string raster = "solid";
            status             = debug.optionalString("static_mesh_raster", raster);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!render::parseStaticMeshRasterCaptureName(raster, parsed.static_mesh_raster)) {
                return core::fail(core::ErrorCode::InvalidArgument, std::string{path} + ".static_mesh_raster is unsupported.");
            }

            std::string view = "scene_camera";
            status           = debug.optionalString("view", view);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!render::parseViewDebugCaptureName(view, parsed.view)) {
                return core::fail(core::ErrorCode::InvalidArgument, std::string{path} + ".view is unsupported.");
            }

            std::string projection = "scene_camera";
            status                 = debug.optionalString("projection", projection);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!render::parseProjectionDebugCaptureName(projection, parsed.projection)) {
                return core::fail(core::ErrorCode::InvalidArgument, std::string{path} + ".projection is unsupported.");
            }

            std::string ibl_backend = std::string{render::iblBackendCaptureName(parsed.ibl_backend)};
            status                  = debug.optionalString("ibl_backend", ibl_backend);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!render::parseIblBackendCaptureName(ibl_backend, parsed.ibl_backend)) {
                return core::fail(core::ErrorCode::InvalidArgument, std::string{path} + ".ibl_backend is unsupported.");
            }

            std::string ibl_update = "auto";
            status                 = debug.optionalString("ibl_update", ibl_update);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!render::parseIblUpdateCaptureName(ibl_update, parsed.ibl_update)) {
                return core::fail(core::ErrorCode::InvalidArgument, std::string{path} + ".ibl_update is unsupported.");
            }
            return parsed;
        }

        [[nodiscard]] Json overlayOptionsJson(render::RenderOverlayOptions const &overlays) {
            Json value                 = Json::object();
            value["world_axes"]        = overlays.show_world_axes;
            value["ground_grid"]       = overlays.show_ground_grid;
            value["world_axes_depth"]  = overlayDepthName(overlays.world_axes_depth);
            value["ground_grid_depth"] = overlayDepthName(overlays.ground_grid_depth);
            return value;
        }

        [[nodiscard]] core::Result<render::RenderOverlayOptions> parseOverlayOptions(
            Json const      &value,
            std::string_view path
        ) {
            json_io::JsonObjectView      overlays{value, std::string{path}};
            render::RenderOverlayOptions parsed;

            core::Status status = overlays.optionalBool("world_axes", parsed.show_world_axes);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            status = overlays.optionalBool("ground_grid", parsed.show_ground_grid);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }

            std::string world_axes_depth = "always_visible";
            status                       = overlays.optionalString("world_axes_depth", world_axes_depth);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!parseOverlayDepth(world_axes_depth, parsed.world_axes_depth)) {
                return core::fail(core::ErrorCode::InvalidArgument, std::string{path} + ".world_axes_depth is unsupported.");
            }

            std::string ground_grid_depth = "depth_tested";
            status                        = overlays.optionalString("ground_grid_depth", ground_grid_depth);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!parseOverlayDepth(ground_grid_depth, parsed.ground_grid_depth)) {
                return core::fail(core::ErrorCode::InvalidArgument, std::string{path} + ".ground_grid_depth is unsupported.");
            }
            return parsed;
        }

        [[nodiscard]] core::Status validateHeader(Json const &value) {
            json_io::JsonObjectView root{value, "capture"};

            std::string  format;
            core::Status status = root.requiredString("format", format);
            if (!core::ok(status)) {
                return status;
            }
            if (format != kCaptureFormat) {
                return core::fail(core::ErrorCode::UnsupportedFormat, "Unsupported capture format: " + format);
            }

            int version = 0;
            status      = root.requiredInt("version", version);
            if (!core::ok(status)) {
                return status;
            }
            if (version != kCaptureVersion) {
                return core::fail(core::ErrorCode::UnsupportedFormat, "Unsupported capture version.");
            }
            return {};
        }

        [[nodiscard]] core::Result<RenderShotRequest> parseRenderShot(Json const &value) {
            json_io::JsonObjectView render_shot{value, "capture.render_shot"};

            RenderShotRequest request;
            core::Status      status = render_shot.requiredPositiveInt("width", request.width);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            status = render_shot.requiredPositiveInt("height", request.height);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            status = render_shot.requiredPositiveInt("frames", request.frames);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }

            std::string toolchain = "glsl";
            status                = render_shot.optionalString("shader_toolchain", toolchain);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!parseShaderToolchain(toolchain, request.shader_toolchain)) {
                return core::fail(core::ErrorCode::InvalidArgument, "capture.render_shot.shader_toolchain is unsupported.");
            }

            status = render_shot.optionalPath("output", request.output_path);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (render_shot.optionalField("metadata") != nullptr) {
                return core::fail(core::ErrorCode::UnsupportedFormat, "capture.render_shot.metadata is not supported in capture v2.");
            }
            if (Json const *debug_json = render_shot.optionalField("debug"); debug_json != nullptr) {
                if (!debug_json->is_object()) {
                    return core::fail(core::ErrorCode::ParseError, "capture.render_shot.debug must be an object.");
                }
                core::Result<render::RenderDebugOptions> debug =
                    parseDebugOptions(*debug_json, "capture.render_shot.debug");
                if (!core::ok(debug)) {
                    return core::fail(debug.error());
                }
                request.debug = *debug;
            }
            if (Json const *overlays_json = render_shot.optionalField("overlays"); overlays_json != nullptr) {
                if (!overlays_json->is_object()) {
                    return core::fail(core::ErrorCode::ParseError, "capture.render_shot.overlays must be an object.");
                }
                core::Result<render::RenderOverlayOptions> overlays =
                    parseOverlayOptions(*overlays_json, "capture.render_shot.overlays");
                if (!core::ok(overlays)) {
                    return core::fail(overlays.error());
                }
                request.overlays = *overlays;
            }
            return request;
        }

        [[nodiscard]] core::Result<RenderShotReport> parseRenderShotReport(Json const &value) {
            json_io::JsonObjectView result{value, "capture.result"};

            RenderShotReport parsed;
            core::Status     status = result.requiredPositiveInt("frame", parsed.frame);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            status = result.requiredPositiveInt("width", parsed.width);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            status = result.requiredPositiveInt("height", parsed.height);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }

            std::string screenshot;
            status = result.requiredString("screenshot", screenshot);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            parsed.screenshot_path = screenshot;

            status = result.requiredString("app_name", parsed.app_name);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            status = result.requiredString("viewport_name", parsed.viewport_name);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }

            std::string toolchain = "glsl";
            status                = result.requiredString("shader_toolchain", toolchain);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!parseShaderToolchain(toolchain, parsed.shader_toolchain)) {
                return core::fail(core::ErrorCode::InvalidArgument, "capture.result.shader_toolchain is unsupported.");
            }

            core::Result<Json const *> const debug_json = result.requiredField("debug");
            if (!core::ok(debug_json)) {
                return core::fail(debug_json.error());
            }
            if (!(**debug_json).is_object()) {
                return core::fail(core::ErrorCode::ParseError, "capture.result.debug must be an object.");
            }
            core::Result<render::RenderDebugOptions> debug =
                parseDebugOptions(**debug_json, "capture.result.debug");
            if (!core::ok(debug)) {
                return core::fail(debug.error());
            }
            parsed.debug = *debug;

            core::Result<Json const *> const overlays_json = result.requiredField("overlays");
            if (!core::ok(overlays_json)) {
                return core::fail(overlays_json.error());
            }
            if (!(**overlays_json).is_object()) {
                return core::fail(core::ErrorCode::ParseError, "capture.result.overlays must be an object.");
            }
            core::Result<render::RenderOverlayOptions> overlays =
                parseOverlayOptions(**overlays_json, "capture.result.overlays");
            if (!core::ok(overlays)) {
                return core::fail(overlays.error());
            }
            parsed.overlays = *overlays;

            status = result.optionalString("asset", parsed.asset);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            status = result.optionalString("scene_source", parsed.scene_source);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            return parsed;
        }

        [[nodiscard]] Json renderShotJson(RenderShotRequest const &request) {
            Json result                = Json::object();
            result["width"]            = request.width;
            result["height"]           = request.height;
            result["frames"]           = request.frames;
            result["shader_toolchain"] = shader::shaderToolchainName(request.shader_toolchain);
            result["output"]           = request.output_path.generic_string();
            result["debug"]            = debugOptionsJson(request.debug);
            result["overlays"]         = overlayOptionsJson(request.overlays);
            return result;
        }

        [[nodiscard]] Json renderShotReportJson(RenderShotReport const &result) {
            Json value                = Json::object();
            value["frame"]            = result.frame;
            value["width"]            = result.width;
            value["height"]           = result.height;
            value["screenshot"]       = result.screenshot_path.generic_string();
            value["app_name"]         = result.app_name;
            value["viewport_name"]    = result.viewport_name;
            value["shader_toolchain"] = shader::shaderToolchainName(result.shader_toolchain);
            value["debug"]            = debugOptionsJson(result.debug);
            value["overlays"]         = overlayOptionsJson(result.overlays);
            if (!result.asset.empty()) {
                value["asset"] = result.asset;
            }
            if (!result.scene_source.empty()) {
                value["scene_source"] = result.scene_source;
            }
            return value;
        }

    } // namespace

    core::Result<CaptureAsset> captureAssetFromJson(io::json::Value const &value) {
        core::Status status = validateHeader(value);
        if (!core::ok(status)) {
            return core::fail(status.error());
        }

        json_io::JsonObjectView root{value, "capture"};
        if (root.optionalField("scene_path") != nullptr) {
            return core::fail(core::ErrorCode::UnsupportedFormat, "capture.scene_path is not supported in capture v2.");
        }

        core::Result<Json const *> const scene_json = root.requiredField("scene");
        if (!core::ok(scene_json)) {
            return core::fail(scene_json.error());
        }
        core::Result<persist::scene::SceneAsset> scene_asset =
            persist::scene::sceneAssetFromJson(**scene_json);
        if (!core::ok(scene_asset)) {
            return core::fail(scene_asset.error());
        }

        core::Result<Json const *> const render_shot_json = root.requiredField("render_shot");
        if (!core::ok(render_shot_json)) {
            return core::fail(render_shot_json.error());
        }
        if (!(**render_shot_json).is_object()) {
            return core::fail(core::ErrorCode::ParseError, "capture.render_shot must be an object.");
        }
        core::Result<RenderShotRequest> request = parseRenderShot(**render_shot_json);
        if (!core::ok(request)) {
            return core::fail(request.error());
        }

        std::optional<RenderShotReport> parsed_result;
        if (Json const *result_value = root.optionalField("result"); result_value != nullptr) {
            if (!result_value->is_object()) {
                return core::fail(core::ErrorCode::ParseError, "capture.result must be an object.");
            }
            core::Result<RenderShotReport> result = parseRenderShotReport(*result_value);
            if (!core::ok(result)) {
                return core::fail(result.error());
            }
            parsed_result = *result;
        }

        return CaptureAsset{
            .scene       = *scene_asset,
            .render_shot = *request,
            .result      = parsed_result,
        };
    }

    core::Result<io::json::Value> captureAssetToJson(CaptureAsset const &asset) {
        core::Result<Json> scene_json = persist::scene::sceneAssetToJson(asset.scene);
        if (!core::ok(scene_json)) {
            return core::fail(scene_json.error());
        }

        Json root           = Json::object();
        root["format"]      = kCaptureFormat;
        root["version"]     = kCaptureVersion;
        root["scene"]       = *scene_json;
        root["render_shot"] = renderShotJson(asset.render_shot);
        if (asset.result.has_value()) {
            root["result"] = renderShotReportJson(*asset.result);
        }
        return root;
    }

} // namespace delta::grfx::persist::capture
