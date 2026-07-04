#include "engine/application.hpp"
#include "engine/engine.hpp"
#include "engine/runtime_api.hpp"

#include <doctest/doctest.h>

#include <memory>

#include "feature/builtin.hpp"
#include "runtime/frame.hpp"
#include "runtime/layer.hpp"

namespace delta::grfx {
    namespace {

        class TestLayer final : public runtime::RuntimeLayer {
          public:
            bool onAttach(runtime::RuntimeAccess &) override {
                return true;
            }

            void onDetach(runtime::RuntimeAccess &) override {}

            void onUpdate(runtime::RuntimeFrame &) override {}

            void onUi(runtime::RuntimeFrame &) override {}
        };

        TEST_CASE("Application accepts layers before initialization") {
            Application app;

            CHECK(app.addLayer(std::make_unique<TestLayer>()));
        }

        TEST_CASE("Application exposes frame callback type") {
            runtime::RuntimeFrameCallback callback = [](runtime::RuntimeFrame &frame) {
                (void) frame;
            };

            CHECK(static_cast<bool>(callback));
        }

        TEST_CASE("Application exposes runtime access and convenience accessors") {
            auto runtime_accessor = static_cast<runtime::RuntimeAccess &(Application::*) () noexcept>(
                &Application::runtime
            );
            auto const_runtime_accessor =
                static_cast<runtime::RuntimeAccess const &(Application::*) () const noexcept>(
                    &Application::runtime
                );
            auto assets_accessor = static_cast<asset::AssetServer &(Application::*) () noexcept>(
                &Application::assets
            );
            auto scene_accessor = static_cast<scene::SceneServer &(Application::*) () noexcept>(&Application::scene);
            auto const_scene_accessor =
                static_cast<scene::SceneServer const &(Application::*) () const noexcept>(
                    &Application::scene
                );
            auto world_accessor  = static_cast<scene::World &(Application::*) () noexcept>(&Application::world);
            auto render_accessor = static_cast<render::RenderServer &(Application::*) () noexcept>(
                &Application::render
            );
            auto input_accessor = static_cast<input::InputSnapshot const &(Application::*) () const noexcept>(
                &Application::input
            );

            CHECK(runtime_accessor != nullptr);
            CHECK(const_runtime_accessor != nullptr);
            CHECK(assets_accessor != nullptr);
            CHECK(scene_accessor != nullptr);
            CHECK(const_scene_accessor != nullptr);
            CHECK(world_accessor != nullptr);
            CHECK(render_accessor != nullptr);
            CHECK(input_accessor != nullptr);
        }

        TEST_CASE("AppConfig describes startup environment without scene bootstrap config") {
            AppConfig config{};
            config.app_name                 = "Runtime API Test";
            config.render.backend           = RenderBackend::OpenGL;
            config.threading                = ThreadingMode::SingleThread;
            config.enable_editor            = false;
            config.runtime_viewport.enabled = true;
            config.runtime_viewport.present = true;
            config.runtime_viewport.name    = "TestViewport";
            config.runtime_viewport.width   = 320;
            config.runtime_viewport.height  = 180;

            CHECK(config.app_name == "Runtime API Test");
            CHECK(config.window.visible);
            CHECK(config.window.focused);
            CHECK(config.render.backend == RenderBackend::OpenGL);
            CHECK(config.threading == ThreadingMode::SingleThread);
            CHECK_FALSE(config.enable_editor);
            CHECK(config.runtime_viewport.enabled);
            CHECK(config.runtime_viewport.present);
            CHECK(config.runtime_viewport.name == "TestViewport");
            CHECK(config.runtime_viewport.width == 320);
            CHECK(config.runtime_viewport.height == 180);
        }

        TEST_CASE("WindowSubsystem reports unsupported SDL3 backend") {
            WindowSubsystem window;
            WindowDesc      desc{};
            desc.backend = WindowBackend::Sdl3;

            core::Status status = window.startup(desc);

            CHECK_FALSE(core::ok(status));
            CHECK(status.error().code == core::ErrorCode::UnsupportedOperation);
        }

        TEST_CASE("RenderSubsystem reports unsupported Vulkan backend") {
            WindowSubsystem     window;
            AssetSubsystem      asset;
            RenderSubsystem     render;
            RenderSubsystemDesc desc{};
            desc.backend = RenderBackend::Vulkan;

            core::Status status = render.startup(desc, window, asset);

            CHECK_FALSE(core::ok(status));
            CHECK(status.error().code == core::ErrorCode::UnsupportedOperation);
        }

        TEST_CASE("Application run reports automatic initialization failure") {
            AppConfig config{};
            config.window.backend = WindowBackend::Sdl3;
            Application app{config};

            core::Status status = app.run();

            CHECK_FALSE(core::ok(status));
            CHECK(status.error().code == core::ErrorCode::UnsupportedOperation);
        }

        TEST_CASE("runtime API aliases expose common public scene types") {
            EntityPreset              preset = entityPreset("Alias").build();
            StaticMeshComponent       static_mesh{};
            TransformComponent        transform{};
            DirectionalLightComponent light{};
            PointLightComponent       point_light{};
            StaticMeshAssetRef        mesh_ref = assetStaticMeshAssetRef(
                "content://models/test.obj",
                WorldSpaceId::DefaultWorld,
                WorldSpaceId::DefaultWorld
            );
            MaterialAssetRef material = assetMaterialAssetRef("content://materials/test.material");
            EntityId         entity{};

            static_mesh.mesh     = mesh_ref;
            static_mesh.material = material;
            preset               = entityPreset("Alias").transform(transform).with(static_mesh).with(light).with(point_light).build();

            CHECK(preset.name == "Alias");
            CHECK(preset.hasComponent<TransformComponent>());
            CHECK(preset.hasComponent<StaticMeshComponent>());
            CHECK(preset.hasComponent<DirectionalLightComponent>());
            CHECK(preset.hasComponent<PointLightComponent>());
            CHECK(mesh_ref.asset_id.isValid());
            CHECK(mesh_ref.source_space == WorldSpaceId::DefaultWorld);
            CHECK(mesh_ref.target_space == WorldSpaceId::DefaultWorld);
            CHECK(material.asset_id.isValid());
            CHECK_FALSE(entity.isValid());
        }

        TEST_CASE("runtime API exposes entity preset builder spawn shape") {
            EntityPreset const preset =
                staticMeshPreset("BuilderAlias")
                    .staticMesh("content://models/test.obj", WorldSpaceId::DefaultWorld, WorldSpaceId::DefaultWorld)
                    .material("content://materials/test.material")
                    .build();
            StaticMeshComponent const *static_mesh = preset.component<StaticMeshComponent>();

            CHECK(static_mesh != nullptr);
            if (static_mesh == nullptr) {
                return;
            }
            CHECK(preset.name == "BuilderAlias");
            CHECK(static_mesh->mesh.canonical_uri == "content://models/test.obj");
            CHECK(static_mesh->mesh.source_space == WorldSpaceId::DefaultWorld);
            CHECK(static_mesh->mesh.target_space == WorldSpaceId::DefaultWorld);
            CHECK(static_mesh->material == assetMaterialAssetRef("content://materials/test.material"));
        }

        TEST_CASE("runtime API exposes light preset builder spawn shape") {
            EntityPreset const directional =
                directionalLightPreset("Sun")
                    .color({1.0F, 0.95F, 0.85F})
                    .intensity(1.5F)
                    .build();
            EntityPreset const point =
                pointLightPreset("Lamp")
                    .position({1.0F, 2.0F, 3.0F})
                    .color({0.4F, 0.6F, 1.0F})
                    .intensity(3.0F)
                    .range(8.0F)
                    .build();

            DirectionalLightComponent const *directional_light =
                directional.component<DirectionalLightComponent>();
            PointLightComponent const *point_light     = point.component<PointLightComponent>();
            TransformComponent const  *point_transform = point.component<TransformComponent>();

            CHECK(directional_light != nullptr);
            CHECK(point_light != nullptr);
            CHECK(point_transform != nullptr);
            if (directional_light == nullptr || point_light == nullptr || point_transform == nullptr) {
                return;
            }
            CHECK(directional_light->intensity == 1.5F);
            CHECK(point_transform->translation == math::Vec3{1.0F, 2.0F, 3.0F});
            CHECK(point_light->range == 8.0F);
        }

        TEST_CASE("RuntimeAccess exposes scene server accessor") {
            auto scene_accessor = static_cast<scene::SceneServer &(runtime::RuntimeAccess::*) () noexcept>(
                &runtime::RuntimeAccess::scene
            );
            auto const_scene_accessor =
                static_cast<scene::SceneServer const &(runtime::RuntimeAccess::*) () const noexcept>(
                    &runtime::RuntimeAccess::scene
                );

            CHECK(scene_accessor != nullptr);
            CHECK(const_scene_accessor != nullptr);
        }

        TEST_CASE("SceneServer spawns presets through builtin scene registry") {
            scene::World       world;
            scene::SceneServer scene_server{
                world,
                feature::builtinFeatureCatalog().sceneComponentRegistry(),
            };

            scene::EntityId const entity = scene_server.spawn(
                staticMeshPreset("RuntimeMesh")
                    .staticMesh("content://models/test.obj", WorldSpaceId::DefaultWorld, WorldSpaceId::DefaultWorld)
                    .build()
            );

            CHECK(world.isAlive(entity));
            if (!world.isAlive(entity)) {
                return;
            }
            CHECK(world.hasComponent<StaticMeshComponent>(entity));
        }

    } // namespace
} // namespace delta::grfx
