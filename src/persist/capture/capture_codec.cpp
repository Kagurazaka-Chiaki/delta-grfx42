#include "persist/capture/capture_codec.hpp"

#include "core/result.hpp"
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

        [[nodiscard]] std::string_view staticMeshShaderName(render::StaticMeshShaderVariant shader) noexcept {
            switch (shader) {
                case render::StaticMeshShaderVariant::Primitive:
                    return "primitive";
                case render::StaticMeshShaderVariant::FlatLit:
                    return "flat_lit";
                case render::StaticMeshShaderVariant::Pbr:
                    return "pbr";
                case render::StaticMeshShaderVariant::DebugNormalColor:
                    return "debug_normal_color";
            }
            return "unknown";
        }

        [[nodiscard]] bool parseStaticMeshShader(std::string_view text, render::StaticMeshShaderVariant &shader) {
            if (text == "primitive") {
                shader = render::StaticMeshShaderVariant::Primitive;
                return true;
            }
            if (text == "flat_lit") {
                shader = render::StaticMeshShaderVariant::FlatLit;
                return true;
            }
            if (text == "pbr") {
                shader = render::StaticMeshShaderVariant::Pbr;
                return true;
            }
            if (text == "debug_normal_color") {
                shader = render::StaticMeshShaderVariant::DebugNormalColor;
                return true;
            }
            return false;
        }

        [[nodiscard]] std::string_view pbrDebugName(render::PbrDebugMode mode) noexcept {
            switch (mode) {
                case render::PbrDebugMode::Final:
                    return "final";
                case render::PbrDebugMode::DirectSpecular:
                    return "direct_specular";
                case render::PbrDebugMode::DiffuseIbl:
                    return "diffuse_ibl";
                case render::PbrDebugMode::PrefilteredSpecular:
                    return "prefiltered_specular";
                case render::PbrDebugMode::SpecularBrdf:
                    return "specular_brdf";
                case render::PbrDebugMode::SpecularIbl:
                    return "specular_ibl";
                case render::PbrDebugMode::PrefilteredSpecularF0:
                    return "prefiltered_specular_f0";
                case render::PbrDebugMode::SpecularWeight:
                    return "specular_weight";
                case render::PbrDebugMode::F0:
                    return "f0";
                case render::PbrDebugMode::MetallicRoughness:
                    return "metallic_roughness";
            }
            return "unknown";
        }

        [[nodiscard]] bool parsePbrDebug(std::string_view text, render::PbrDebugMode &mode) {
            if (text == "final") {
                mode = render::PbrDebugMode::Final;
                return true;
            }
            if (text == "direct_specular" || text == "direct-specular") {
                mode = render::PbrDebugMode::DirectSpecular;
                return true;
            }
            if (text == "diffuse_ibl" || text == "diffuse-ibl") {
                mode = render::PbrDebugMode::DiffuseIbl;
                return true;
            }
            if (text == "prefiltered_specular" || text == "prefiltered-specular") {
                mode = render::PbrDebugMode::PrefilteredSpecular;
                return true;
            }
            if (text == "specular_brdf" || text == "specular-brdf") {
                mode = render::PbrDebugMode::SpecularBrdf;
                return true;
            }
            if (text == "specular_ibl" || text == "specular-ibl") {
                mode = render::PbrDebugMode::SpecularIbl;
                return true;
            }
            if (text == "prefiltered_specular_f0" || text == "prefiltered-specular-f0") {
                mode = render::PbrDebugMode::PrefilteredSpecularF0;
                return true;
            }
            if (text == "specular_weight" || text == "specular-weight") {
                mode = render::PbrDebugMode::SpecularWeight;
                return true;
            }
            if (text == "f0") {
                mode = render::PbrDebugMode::F0;
                return true;
            }
            if (text == "metallic_roughness" || text == "metallic-roughness") {
                mode = render::PbrDebugMode::MetallicRoughness;
                return true;
            }
            return false;
        }

        [[nodiscard]] std::string_view staticMeshRasterName(render::StaticMeshRasterMode mode) noexcept {
            switch (mode) {
                case render::StaticMeshRasterMode::Solid:
                    return "solid";
                case render::StaticMeshRasterMode::Wireframe:
                    return "wireframe";
            }
            return "unknown";
        }

        [[nodiscard]] bool parseStaticMeshRaster(std::string_view text, render::StaticMeshRasterMode &mode) {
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

        [[nodiscard]] std::string_view viewDebugName(render::ViewDebugMode mode) noexcept {
            switch (mode) {
                case render::ViewDebugMode::SceneCamera:
                    return "scene_camera";
                case render::ViewDebugMode::FixedTranslate:
                    return "fixed_translate";
            }
            return "unknown";
        }

        [[nodiscard]] bool parseViewDebug(std::string_view text, render::ViewDebugMode &mode) {
            if (text == "scene_camera") {
                mode = render::ViewDebugMode::SceneCamera;
                return true;
            }
            if (text == "fixed_translate") {
                mode = render::ViewDebugMode::FixedTranslate;
                return true;
            }
            return false;
        }

        [[nodiscard]] std::string_view projectionDebugName(render::ProjectionDebugMode mode) noexcept {
            switch (mode) {
                case render::ProjectionDebugMode::SceneCamera:
                    return "scene_camera";
                case render::ProjectionDebugMode::Identity:
                    return "identity";
                case render::ProjectionDebugMode::Orthographic:
                    return "orthographic";
            }
            return "unknown";
        }

        [[nodiscard]] bool parseProjectionDebug(std::string_view text, render::ProjectionDebugMode &mode) {
            if (text == "scene_camera") {
                mode = render::ProjectionDebugMode::SceneCamera;
                return true;
            }
            if (text == "identity") {
                mode = render::ProjectionDebugMode::Identity;
                return true;
            }
            if (text == "orthographic") {
                mode = render::ProjectionDebugMode::Orthographic;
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
            value["static_mesh_shader"] = staticMeshShaderName(debug.static_mesh_shader);
            value["pbr_debug"]          = pbrDebugName(debug.pbr_debug_mode);
            value["static_mesh_raster"] = staticMeshRasterName(debug.static_mesh_raster);
            value["view"]               = viewDebugName(debug.view);
            value["projection"]         = projectionDebugName(debug.projection);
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
            if (!parseStaticMeshShader(static_mesh_shader, parsed.static_mesh_shader)) {
                return core::fail(core::ErrorCode::InvalidArgument, std::string{path} + ".static_mesh_shader is unsupported.");
            }

            std::string pbr_debug = "final";
            status                = debug.optionalString("pbr_debug", pbr_debug);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!parsePbrDebug(pbr_debug, parsed.pbr_debug_mode)) {
                return core::fail(core::ErrorCode::InvalidArgument, std::string{path} + ".pbr_debug is unsupported.");
            }

            std::string raster = "solid";
            status             = debug.optionalString("static_mesh_raster", raster);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!parseStaticMeshRaster(raster, parsed.static_mesh_raster)) {
                return core::fail(core::ErrorCode::InvalidArgument, std::string{path} + ".static_mesh_raster is unsupported.");
            }

            std::string view = "scene_camera";
            status           = debug.optionalString("view", view);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!parseViewDebug(view, parsed.view)) {
                return core::fail(core::ErrorCode::InvalidArgument, std::string{path} + ".view is unsupported.");
            }

            std::string projection = "scene_camera";
            status                 = debug.optionalString("projection", projection);
            if (!core::ok(status)) {
                return core::fail(status.error());
            }
            if (!parseProjectionDebug(projection, parsed.projection)) {
                return core::fail(core::ErrorCode::InvalidArgument, std::string{path} + ".projection is unsupported.");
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

        [[nodiscard]] core::Result<RenderShotResult> parseResult(Json const &value) {
            json_io::JsonObjectView result{value, "capture.result"};

            RenderShotResult parsed;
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

        [[nodiscard]] Json resultJson(RenderShotResult const &result) {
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

        std::optional<RenderShotResult> parsed_result;
        if (Json const *result_value = root.optionalField("result"); result_value != nullptr) {
            if (!result_value->is_object()) {
                return core::fail(core::ErrorCode::ParseError, "capture.result must be an object.");
            }
            core::Result<RenderShotResult> result = parseResult(*result_value);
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
            root["result"] = resultJson(*asset.result);
        }
        return root;
    }

} // namespace delta::grfx::persist::capture
