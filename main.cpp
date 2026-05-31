#include "core/logger.hpp"
#include "engine/application.hpp"
#include "engine/sample_scene.hpp"
#include "render/core/debug_options.hpp"
#include "shader/source.hpp"

#include <cstdlib>
#include <string>
#include <string_view>

namespace grfx = delta::grfx;

namespace {

    constexpr std::string_view kShowcaseAppName        = "delta-grfx02 Avocado Showcase";
    constexpr std::string_view kShowcaseModelUri       = "content://models/Avocado.glb";
    constexpr std::string_view kShowcaseEnvironmentUri = "content://textures/field.hdr";
    constexpr float            kShowcaseAspectRatio    = 16.0F / 9.0F;

} // namespace

int main() {
    grfx::AppConfig config{};
    config.app_name                = std::string{kShowcaseAppName};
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

    status = grfx::populateSampleScene(app, kShowcaseModelUri, kShowcaseAspectRatio, kShowcaseEnvironmentUri);
    if (!status.has_value()) {
        DELTA_GRFX_LOG_ERROR("{}", status.error().message);
        return EXIT_FAILURE;
    }

    status = app.run();
    if (!status.has_value()) {
        DELTA_GRFX_LOG_ERROR("runtime failed: {}", status.error().message);
        return EXIT_FAILURE;
    }

    return app.exitCode();
}
