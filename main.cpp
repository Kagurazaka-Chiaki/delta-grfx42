#include "core/logger.hpp"
#include "engine/application.hpp"
#include "render/core/debug_options.hpp"
#include "shader/source.hpp"

#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>

#include "persist/scene/scene_file.hpp"

namespace grfx = delta::grfx;

namespace {

    constexpr std::string_view kReference03AppName   = "delta-grfx02 Reference03 PBR";
    constexpr std::string_view kReference03ScenePath = "content/scenes/reference03_pbr.scene.json";

} // namespace

int main() {
    grfx::AppConfig config{};
    config.app_name                = std::string{kReference03AppName};
    config.render.shader_toolchain = grfx::shader::ShaderToolchain::Glsl;
    config.render.debug            = {
        .static_mesh_shader          = grfx::render::StaticMeshShaderVariant::Pbr,
        .static_mesh_vertex_shader   = {},
        .static_mesh_fragment_shader = {},
        .static_mesh_raster          = grfx::render::StaticMeshRasterMode::Solid,
        .view                        = grfx::render::ViewDebugMode::SceneCamera,
        .projection                  = grfx::render::ProjectionDebugMode::SceneCamera,
    };

    grfx::Application app{config};

    grfx::core::Status status = app.initialize();
    if (!status.has_value()) {
        DELTA_GRFX_LOG_ERROR("startup failed: {}", status.error().message);
        return EXIT_FAILURE;
    }

    status = grfx::persist::scene::loadSceneFile(app.world(), std::filesystem::path{kReference03ScenePath});
    if (!status.has_value()) {
        DELTA_GRFX_LOG_ERROR("scene load failed: {}", status.error().message);
        return EXIT_FAILURE;
    }
    DELTA_GRFX_LOG_INFO("Loaded scene json: {}", kReference03ScenePath);

    status = app.run();
    if (!status.has_value()) {
        DELTA_GRFX_LOG_ERROR("runtime failed: {}", status.error().message);
        return EXIT_FAILURE;
    }

    return app.exitCode();
}
