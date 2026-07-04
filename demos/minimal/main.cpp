#include "camera/projection.hpp"
#include "core/logger.hpp"
#include "engine/application.hpp"
#include "render/core/debug_options.hpp"
#include "shader/source.hpp"

#include <cstdlib>
#include <string>
#include <string_view>

#include "feature/builtin.hpp"
#include "feature/camera/component.hpp"
#include "feature/camera/world_camera.hpp"

namespace grfx = delta::grfx;

namespace {

    constexpr std::string_view kShowcaseAppName     = "delta-grfx42 minimal";
    constexpr std::string_view kShowcaseTeapotUri   = "content://models/teapot.obj";
    constexpr float            kShowcaseAspectRatio = 16.0F / 9.0F;

} // namespace

int main() {
    grfx::AppConfig config{};
    config.app_name                = std::string{kShowcaseAppName};
    config.render.shader_toolchain = grfx::shader::ShaderToolchain::Glsl;
    config.render.debug            = {
        .static_mesh_shader          = grfx::render::StaticMeshShaderVariant::FlatLit,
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

    auto const &scene_registry = grfx::feature::builtinFeatureCatalog().sceneComponentRegistry();
    app.world().reset();

    // 创建主相机。
    grfx::camera::Camera camera{};
    camera.setCameraToWorld(grfx::scene::defaultCameraToWorld(app.world()));
    grfx::camera::Projection projection = camera.projection();
    grfx::camera::setAspectRatio(projection, kShowcaseAspectRatio);
    camera.setProjection(projection);
    grfx::EntityId const camera_entity = app.world().spawn(
        scene_registry,
        grfx::entityPreset("Camera")
            .with(grfx::scene::transformComponentFromCamera(camera))
            .with(grfx::scene::cameraComponentFromCamera(camera))
            .build()
    );
    (void) grfx::scene::setMainCamera(app.world(), camera_entity);

    // 创建天空盒。
    (void) app.world().spawn(scene_registry, grfx::skyboxPreset().build());

    // 创建主方向光。
    (void) app.world().spawn(
        scene_registry,
        grfx::directionalLightPreset("Sun").color({1.0F, 0.95F, 0.85F}).intensity(1.0F).build()
    );

    // 创建 teapot obj。
    grfx::TransformComponent const teapot_transform{
        .translation = {0.0F, -0.55F, 0.08F},
        .rotation    = {},
        .scale       = {0.35F, 0.35F, 0.35F},
    };
    (void) app.world().spawn(
        scene_registry,
        grfx::staticMeshPreset("Utah Teapot")
            .transform(teapot_transform)
            .staticMesh(std::string{kShowcaseTeapotUri})
            .build()
    );

    status = app.run();
    if (!status.has_value()) {
        DELTA_GRFX_LOG_ERROR("runtime failed: {}", status.error().message);
        return EXIT_FAILURE;
    }

    return app.exitCode();
}
