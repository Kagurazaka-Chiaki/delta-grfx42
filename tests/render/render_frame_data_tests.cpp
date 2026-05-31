#include "math/vector.hpp"
#include "render/core/render_frame_data.hpp"
#include "render/extract/registry.hpp"
#include "render/extract/render_extraction.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include "feature/directional_light/component.hpp"
#include "feature/model/component.hpp"
#include "feature/point_light/component.hpp"
#include "feature/skybox/component.hpp"
#include "feature/static_mesh/component.hpp"

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] scene::EntityId spawnStaticMeshEntity(scene::World &world) {
            scene::EntityId const entity = world.createEntity("StaticMesh");
            world.setComponent(entity, scene::TransformComponent{});
            world.setComponent(entity, scene::StaticMeshComponent{});
            return entity;
        }

        TEST_CASE("render frame data registers builtin extractors in stable order") {
            RenderExtractionRegistry registry;

            registerBuiltinRenderExtractors(registry);

            std::span<RenderExtractorDesc const> const extractors = registry.extractors();
            CHECK(extractors.size() == 6U);
            if (extractors.size() != 6U) {
                return;
            }
            CHECK(extractors[0].name == "directional_light");
            CHECK(extractors[1].name == "point_light");
            CHECK(extractors[2].name == "skybox");
            CHECK(extractors[3].name == "static_mesh");
            CHECK(extractors[4].name == "model");
            CHECK(extractors[5].name == "environment");
        }

        TEST_CASE("render frame data extraction returns empty render lists for default world") {
            scene::World world{};

            RenderFrameData const frame = extractRenderFrameData(world);

            CHECK(frame.static_meshes.empty());
            CHECK(frame.models.empty());
            CHECK(frame.directional_lights.empty());
            CHECK(frame.point_lights.empty());
            CHECK_FALSE(frame.skybox.has_value());
            CHECK(frame.environment.sky_color == math::Vec3{0.0F, 0.0F, 0.0F});
            CHECK(frame.environment.ground_color == math::Vec3{0.0F, 0.0F, 0.0F});
            CHECK(frame.environment.diffuse_intensity == 0.0F);
            CHECK(frame.environment.specular_intensity == 0.0F);
        }

        TEST_CASE("render frame data extraction carries static mesh render items") {
            scene::World          world{};
            scene::EntityId const entity = spawnStaticMeshEntity(world);
            (void) entity;

            RenderFrameData const frame = extractRenderFrameData(world);

            CHECK(frame.static_meshes.size() == 1U);
            CHECK(frame.models.empty());
            CHECK(frame.directional_lights.empty());
            CHECK(frame.point_lights.empty());
        }

        TEST_CASE("render frame data extraction carries model render items") {
            scene::World          world{};
            scene::EntityId const entity = world.createEntity("Model");
            scene::ModelComponent model{};
            model.model = asset::model::assetModelAssetRef("content://models/Avocado.glb");
            world.setComponent(entity, scene::TransformComponent{});
            world.setComponent(entity, model);

            RenderFrameData const frame = extractRenderFrameData(world);

            CHECK(frame.static_meshes.empty());
            CHECK(frame.models.size() == 1U);
            if (frame.models.size() == 1U) {
                CHECK(frame.models.front().model.canonical_uri == "content://models/Avocado.glb");
            }
        }

        TEST_CASE("render frame data extraction carries enabled skybox and environment") {
            scene::World           world{};
            scene::SkyboxComponent skybox{};
            skybox.sky_color             = {0.2F, 0.4F, 0.8F};
            skybox.ground_color          = {0.05F, 0.06F, 0.07F};
            skybox.diffuse_intensity     = 0.6F;
            skybox.specular_intensity    = 0.35F;
            scene::EntityId const entity = world.createEntity("Sky");
            world.setComponent(entity, skybox);
            (void) entity;

            RenderFrameData const frame = extractRenderFrameData(world);

            CHECK(frame.skybox.has_value());
            CHECK(frame.environment.sky_color == math::Vec3{0.2F, 0.4F, 0.8F});
            CHECK(frame.environment.ground_color == math::Vec3{0.05F, 0.06F, 0.07F});
            CHECK(frame.environment.diffuse_intensity == 0.6F);
            CHECK(frame.environment.specular_intensity == 0.35F);
        }

        TEST_CASE("render frame data extraction ignores disabled skybox") {
            scene::World           world{};
            scene::SkyboxComponent skybox{};
            skybox.enabled               = false;
            scene::EntityId const entity = world.createEntity("DisabledSky");
            world.setComponent(entity, skybox);
            (void) entity;

            RenderFrameData const frame = extractRenderFrameData(world);

            CHECK_FALSE(frame.skybox.has_value());
            CHECK(frame.environment.sky_color == math::Vec3{0.0F, 0.0F, 0.0F});
            CHECK(frame.environment.ground_color == math::Vec3{0.0F, 0.0F, 0.0F});
            CHECK(frame.environment.diffuse_intensity == 0.0F);
            CHECK(frame.environment.specular_intensity == 0.0F);
        }

        TEST_CASE("render frame data extraction carries enabled directional lights") {
            scene::World          world{};
            scene::EntityId const entity = world.createEntity("Sun");
            world.setComponent(entity, scene::TransformComponent{});
            world.setComponent(
                entity,
                scene::DirectionalLightComponent{
                    .enabled   = true,
                    .color     = {0.7F, 0.8F, 1.0F},
                    .intensity = 2.0F,
            }
            );

            RenderFrameData const frame = extractRenderFrameData(world);

            CHECK(frame.static_meshes.empty());
            CHECK(frame.directional_lights.size() == 1U);
            CHECK(frame.point_lights.empty());
            if (frame.directional_lights.empty()) {
                return;
            }
            CHECK(frame.directional_lights.front().color == math::Vec3{0.7F, 0.8F, 1.0F});
            CHECK(frame.directional_lights.front().intensity == 2.0F);
        }

        TEST_CASE("render frame data extraction skips disabled or transformless directional lights") {
            scene::World          world{};
            scene::EntityId const disabled_light = world.createEntity("DisabledSun");
            world.setComponent(disabled_light, scene::TransformComponent{});
            world.setComponent(disabled_light, scene::DirectionalLightComponent{.enabled = false});

            scene::EntityId const transformless_light = world.createEntity("DetachedSun");
            world.setComponent(transformless_light, scene::DirectionalLightComponent{});

            RenderFrameData const frame = extractRenderFrameData(world);

            CHECK(frame.static_meshes.empty());
            CHECK(frame.directional_lights.empty());
            CHECK(frame.point_lights.empty());
        }

        TEST_CASE("render frame data extraction carries enabled point lights") {
            scene::World          world{};
            scene::EntityId const entity = world.createEntity("Lamp");
            world.setComponent(entity, scene::TransformComponent{
                                           .translation = {1.0F, 2.0F, 3.0F}
            });
            world.setComponent(
                entity,
                scene::PointLightComponent{
                    .enabled   = true,
                    .color     = {1.0F, 0.6F, 0.3F},
                    .intensity = 5.0F,
                    .range     = 12.0F,
            }
            );

            RenderFrameData const frame = extractRenderFrameData(world);

            CHECK(frame.static_meshes.empty());
            CHECK(frame.directional_lights.empty());
            CHECK(frame.point_lights.size() == 1U);
            if (frame.point_lights.empty()) {
                return;
            }
            CHECK(frame.point_lights.front().position == math::Vec3{1.0F, 2.0F, 3.0F});
            CHECK(frame.point_lights.front().color == math::Vec3{1.0F, 0.6F, 0.3F});
            CHECK(frame.point_lights.front().intensity == 5.0F);
            CHECK(frame.point_lights.front().range == 12.0F);
        }

        TEST_CASE("render frame data extraction skips disabled or transformless point lights") {
            scene::World          world{};
            scene::EntityId const disabled_light = world.createEntity("DisabledLamp");
            world.setComponent(disabled_light, scene::TransformComponent{});
            world.setComponent(disabled_light, scene::PointLightComponent{.enabled = false});

            scene::EntityId const transformless_light = world.createEntity("DetachedLamp");
            world.setComponent(transformless_light, scene::PointLightComponent{});

            RenderFrameData const frame = extractRenderFrameData(world);

            CHECK(frame.static_meshes.empty());
            CHECK(frame.directional_lights.empty());
            CHECK(frame.point_lights.empty());
        }

    } // namespace
} // namespace delta::grfx::render
