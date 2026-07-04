#include "core/result.hpp"
#include "render/core/debug_options.hpp"
#include "scene/component/identity/component.hpp"
#include "shader/source.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include "io/json.hpp"
#include "persist/capture/capture_file.hpp"
#include "persist/scene/scene_file.hpp"

namespace delta::grfx::persist::capture {
    namespace {

        [[nodiscard]] std::filesystem::path testFile(std::string const &name) {
            std::error_code       error_code;
            std::filesystem::path root = std::filesystem::temp_directory_path(error_code);
            if (error_code) {
                root = std::filesystem::current_path(error_code);
            }
            return root / name;
        }

        void writeText(std::filesystem::path const &path, std::string const &text) {
            std::ofstream file(path, std::ios::binary);
            file << text;
        }

        TEST_CASE("loadCaptureFile reads embedded scene and render-shot request") {
            std::filesystem::path const path = testFile("delta_grfx_capture.scene.json");
            writeText(path, R"({
  "format": "delta-grfx.capture",
  "version": 2,
  "scene": {
    "format": "delta-grfx.scene",
    "version": 1,
    "entities": [
      {"guid": "0:100", "name": "Box", "components": {}}
    ]
  },
  "render_shot": {
    "width": 320,
    "height": 180,
    "frames": 4,
    "shader_toolchain": "glsl",
    "output": "build/goal/capture.png"
  }
})");

            core::Result<CaptureAsset> const asset = loadCaptureFile(path);

            CHECK(core::ok(asset));
            if (!core::ok(asset)) {
                return;
            }
            CHECK(asset->scene.entities.size() == 1U);
            CHECK(asset->scene.entities.front().name == "Box");
            CHECK(asset->render_shot.width == 320);
            CHECK(asset->render_shot.height == 180);
            CHECK(asset->render_shot.frames == 4);
            CHECK(asset->render_shot.output_path.generic_string() == "build/goal/capture.png");
            CHECK(asset->render_shot.debug.static_mesh_shader == render::StaticMeshShaderVariant::FlatLit);
            CHECK(asset->render_shot.debug.pbr_debug_mode == render::PbrDebugMode::Final);
            CHECK_FALSE(asset->render_shot.overlays.show_world_axes);
            CHECK_FALSE(asset->render_shot.overlays.show_ground_grid);
            CHECK_FALSE(asset->result.has_value());
        }

        TEST_CASE("saveCaptureFile round-trips result paths with generic separators") {
            std::filesystem::path const path = testFile("delta_grfx_capture_result.scene.json");

            persist::scene::SceneEntityAsset entity;
            entity.guid = grfx::scene::EntityGuid{.high = 0, .low = 200};
            entity.name = "CaptureEntity";

            CaptureAsset asset;
            asset.scene.entities.push_back(entity);
            render::RenderDebugOptions debug{};
            debug.static_mesh_shader = render::StaticMeshShaderVariant::PbrReference03;
            debug.pbr_debug_mode     = render::PbrDebugMode::SpecularIbl;
            debug.ibl_backend        = render::IblBackend::Gpu;
            debug.ibl_update         = render::IblUpdateMode::Force;
            asset.render_shot        = RenderShotRequest{
                .width       = 640,
                .height      = 360,
                .frames      = 3,
                .output_path = "build\\goal\\capture_frame.png",
                .debug       = debug,
            };
            asset.result = RenderShotReport{
                .frame            = 3,
                .width            = 640,
                .height           = 360,
                .screenshot_path  = "build\\goal\\capture_frame.png",
                .app_name         = "delta-grfx02",
                .viewport_name    = "RenderShot",
                .shader_toolchain = shader::ShaderToolchain::Glsl,
                .debug            = debug,
                .overlays         = render::RenderOverlayOptions{
                                                                 .show_world_axes  = true,
                                                                 .show_ground_grid = true,
                                                                 },
                .asset        = "content://models/Box.glb",
                .scene_source = "build/goal/smoke_scene.json",
            };

            core::Status const save_status = saveCaptureFile(path, asset);
            CHECK(core::ok(save_status));

            core::Result<CaptureAsset> const loaded = loadCaptureFile(path);
            CHECK(core::ok(loaded));
            if (!core::ok(loaded)) {
                return;
            }
            CHECK(loaded->result.has_value());
            if (!loaded->result.has_value()) {
                return;
            }
            CHECK(loaded->result->screenshot_path.generic_string() == "build/goal/capture_frame.png");
            CHECK(loaded->result->app_name == "delta-grfx02");
            CHECK(loaded->result->viewport_name == "RenderShot");
            CHECK(loaded->result->shader_toolchain == shader::ShaderToolchain::Glsl);
            CHECK(loaded->render_shot.debug.pbr_debug_mode == render::PbrDebugMode::SpecularIbl);
            CHECK(loaded->render_shot.debug.static_mesh_shader == render::StaticMeshShaderVariant::PbrReference03);
            CHECK(loaded->render_shot.debug.ibl_backend == render::IblBackend::Gpu);
            CHECK(loaded->render_shot.debug.ibl_update == render::IblUpdateMode::Force);
            CHECK(loaded->result->debug.static_mesh_shader == render::StaticMeshShaderVariant::PbrReference03);
            CHECK(loaded->result->debug.pbr_debug_mode == render::PbrDebugMode::SpecularIbl);
            CHECK(loaded->result->debug.ibl_backend == render::IblBackend::Gpu);
            CHECK(loaded->result->debug.ibl_update == render::IblUpdateMode::Force);
            CHECK(loaded->result->overlays.show_world_axes);
            CHECK(loaded->result->overlays.show_ground_grid);
            CHECK(loaded->result->asset == "content://models/Box.glb");
            CHECK(loaded->result->scene_source == "build/goal/smoke_scene.json");

            core::Result<io::json::JsonReader> const reader = io::json::JsonReader::parseObjectFile(path, "Capture");
            CHECK(core::ok(reader));
            if (!core::ok(reader)) {
                return;
            }
            std::string screenshot;
            CHECK(core::ok(io::json::JsonObjectView{reader->value().at("result"), "capture.result"}.requiredString("screenshot", screenshot)));
            CHECK(screenshot == "build/goal/capture_frame.png");
            CHECK(reader->value().at("render_shot").find("metadata") == reader->value().at("render_shot").end());
            CHECK(reader->value().at("render_shot").find("debug") != reader->value().at("render_shot").end());
            CHECK(
                reader->value().at("render_shot").at("debug").at("static_mesh_shader").get<std::string>() ==
                "pbr_reference03"
            );
            CHECK(reader->value().at("render_shot").at("debug").at("pbr_debug").get<std::string>() == "specular_ibl");
            CHECK(reader->value().at("render_shot").at("debug").at("ibl_backend").get<std::string>() == "gpu");
            CHECK(reader->value().at("render_shot").at("debug").at("ibl_update").get<std::string>() == "force");
            CHECK(reader->value().at("render_shot").find("overlays") != reader->value().at("render_shot").end());
            CHECK(reader->value().at("result").at("debug").at("pbr_debug").get<std::string>() == "specular_ibl");
            CHECK(reader->value().at("result").at("debug").at("ibl_backend").get<std::string>() == "gpu");
            CHECK(reader->value().at("result").at("debug").at("ibl_update").get<std::string>() == "force");
            CHECK(reader->value().at("result").find("overlays") != reader->value().at("result").end());

            asset.render_shot.debug.pbr_debug_mode = render::PbrDebugMode::SpecularWeight;
            asset.result.reset();
            CHECK(core::ok(saveCaptureFile(path, asset)));
            core::Result<CaptureAsset> const loaded_weight = loadCaptureFile(path);
            CHECK(core::ok(loaded_weight));
            if (core::ok(loaded_weight)) {
                CHECK(loaded_weight->render_shot.debug.pbr_debug_mode == render::PbrDebugMode::SpecularWeight);
                CHECK(loaded_weight->render_shot.debug.ibl_backend == render::IblBackend::Gpu);
                CHECK(loaded_weight->render_shot.debug.ibl_update == render::IblUpdateMode::Force);
            }
        }

        TEST_CASE("loadCaptureFile rejects unsupported capture shapes") {
            std::filesystem::path const v1 = testFile("delta_grfx_capture_v1.scene.json");
            writeText(v1, R"({
  "format": "delta-grfx.capture",
  "version": 1,
  "scene": {"format": "delta-grfx.scene", "version": 1, "entities": []},
  "render_shot": {"width": 1, "height": 1, "frames": 1}
})");
            CHECK_FALSE(core::ok(loadCaptureFile(v1)));

            std::filesystem::path const unsupported = testFile("delta_grfx_capture_unsupported.scene.json");
            writeText(unsupported, R"({
  "format": "delta-grfx.capture",
  "version": 99,
  "scene": {"format": "delta-grfx.scene", "version": 1, "entities": []},
  "render_shot": {"width": 1, "height": 1, "frames": 1}
})");
            CHECK_FALSE(core::ok(loadCaptureFile(unsupported)));

            std::filesystem::path const missing_scene = testFile("delta_grfx_capture_missing_scene.scene.json");
            writeText(missing_scene, R"({
  "format": "delta-grfx.capture",
  "version": 2,
  "render_shot": {"width": 1, "height": 1, "frames": 1}
})");
            CHECK_FALSE(core::ok(loadCaptureFile(missing_scene)));

            std::filesystem::path const scene_path = testFile("delta_grfx_capture_scene_path.scene.json");
            writeText(scene_path, R"({
  "format": "delta-grfx.capture",
  "version": 2,
  "scene_path": "build/goal/smoke_scene.json",
  "render_shot": {"width": 1, "height": 1, "frames": 1}
})");
            CHECK_FALSE(core::ok(loadCaptureFile(scene_path)));

            std::filesystem::path const metadata = testFile("delta_grfx_capture_metadata.scene.json");
            writeText(metadata, R"({
  "format": "delta-grfx.capture",
  "version": 2,
  "scene": {"format": "delta-grfx.scene", "version": 1, "entities": []},
  "render_shot": {"width": 1, "height": 1, "frames": 1, "metadata": "build/goal/frame.json"}
})");
            CHECK_FALSE(core::ok(loadCaptureFile(metadata)));
        }

    } // namespace
} // namespace delta::grfx::persist::capture
