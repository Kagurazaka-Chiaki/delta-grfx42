#include "asset/material/material_asset.hpp"
#include "asset/mesh/static_mesh_asset.hpp"
#include "scene/entity_preset.hpp"

#include <doctest/doctest.h>

#include "coordinate/space.hpp"
#include "feature/directional_light/component.hpp"
#include "feature/directional_light/preset.hpp"
#include "feature/point_light/preset.hpp"
#include "feature/skybox/preset.hpp"
#include "feature/static_mesh/preset.hpp"

namespace delta::grfx::scene {
    namespace {

        TEST_CASE("entity preset builder builds mesh component without world dependency") {
            EntityPreset const preset =
                scene::staticMeshPreset("StandaloneEntity")
                    .staticMesh(
                        "content://models/viking_room.obj",
                        coordinate::WorldSpaceId::DefaultWorld,
                        coordinate::WorldSpaceId::DefaultWorld
                    )
                    .material("content://materials/default.material")
                    .build();

            scene::StaticMeshComponent const *static_mesh =
                preset.component<scene::StaticMeshComponent>();

            CHECK(preset.name == "StandaloneEntity");
            CHECK(static_mesh != nullptr);
            if (static_mesh == nullptr) {
                return;
            }

            CHECK(static_mesh->mesh.canonical_uri == "content://models/viking_room.obj");
            CHECK(static_mesh->mesh.source_space == coordinate::WorldSpaceId::DefaultWorld);
            CHECK(static_mesh->mesh.target_space == coordinate::WorldSpaceId::DefaultWorld);
            CHECK(static_mesh->material == asset::material::assetMaterialAssetRef("content://materials/default.material"));
        }

        TEST_CASE("entity preset builder stores directional light through generic component draft") {
            scene::DirectionalLightComponent const light{
                .enabled   = false,
                .color     = {1.0F, 0.8F, 0.6F},
                .intensity = 2.5F,
            };

            EntityPreset const                      preset    = entityPreset("Sun").with(light).build();
            scene::DirectionalLightComponent const *component = preset.component<scene::DirectionalLightComponent>();

            CHECK(preset.name == "Sun");
            CHECK(component != nullptr);
            if (component == nullptr) {
                return;
            }

            CHECK_FALSE(component->enabled);
            CHECK(component->color == light.color);
            CHECK(component->intensity == light.intensity);
        }

        TEST_CASE("directional light preset builder stores light authoring parameters") {
            EntityPreset const preset =
                scene::directionalLightPreset("Sun")
                    .enabled(false)
                    .color({1.0F, 0.8F, 0.6F})
                    .intensity(2.5F)
                    .build();
            scene::DirectionalLightComponent const *component = preset.component<scene::DirectionalLightComponent>();

            CHECK(preset.name == "Sun");
            CHECK(component != nullptr);
            if (component == nullptr) {
                return;
            }

            CHECK_FALSE(component->enabled);
            CHECK(component->color == math::Vec3{1.0F, 0.8F, 0.6F});
            CHECK(component->intensity == 2.5F);
        }

        TEST_CASE("point light preset builder stores transform and light authoring parameters") {
            EntityPreset const preset =
                scene::pointLightPreset("Lamp")
                    .position({1.0F, 2.0F, 3.0F})
                    .enabled(false)
                    .color({0.3F, 0.5F, 1.0F})
                    .intensity(4.0F)
                    .range(7.5F)
                    .build();
            scene::TransformComponent const  *transform = preset.component<scene::TransformComponent>();
            scene::PointLightComponent const *component = preset.component<scene::PointLightComponent>();

            CHECK(preset.name == "Lamp");
            CHECK(transform != nullptr);
            CHECK(component != nullptr);
            if (transform == nullptr || component == nullptr) {
                return;
            }

            CHECK(transform->translation == math::Vec3{1.0F, 2.0F, 3.0F});
            CHECK_FALSE(component->enabled);
            CHECK(component->color == math::Vec3{0.3F, 0.5F, 1.0F});
            CHECK(component->intensity == 4.0F);
            CHECK(component->range == 7.5F);
        }

        TEST_CASE("skybox preset builder stores default skybox directory") {
            EntityPreset const            preset = scene::skyboxPreset("Outdoor Sky").build();
            scene::SkyboxComponent const *skybox =
                preset.component<scene::SkyboxComponent>();

            CHECK(preset.name == "Outdoor Sky");
            CHECK(skybox != nullptr);
            if (skybox == nullptr) {
                return;
            }

            CHECK(skybox->enabled);
            CHECK(skybox->faces.right.canonical_uri == "content://skybox/sky_right.jpg");
            CHECK(skybox->faces.left.canonical_uri == "content://skybox/sky_left.jpg");
            CHECK(skybox->faces.top.canonical_uri == "content://skybox/sky_top.jpg");
            CHECK(skybox->faces.bottom.canonical_uri == "content://skybox/sky_bottom.jpg");
            CHECK(skybox->faces.front.canonical_uri == "content://skybox/sky_front.jpg");
            CHECK(skybox->faces.back.canonical_uri == "content://skybox/sky_back.jpg");
        }

        TEST_CASE("skybox preset builder creates face set from custom directory") {
            EntityPreset const            preset = scene::skyboxPreset()
                                                       .directory("content://custom_sky")
                                                       .build();
            scene::SkyboxComponent const *skybox = preset.component<scene::SkyboxComponent>();

            CHECK(preset.name == "Skybox");
            CHECK(skybox != nullptr);
            if (skybox == nullptr) {
                return;
            }

            CHECK(skybox->faces.right.canonical_uri == "content://custom_sky/sky_right.jpg");
            CHECK(skybox->faces.left.canonical_uri == "content://custom_sky/sky_left.jpg");
            CHECK(skybox->faces.top.canonical_uri == "content://custom_sky/sky_top.jpg");
            CHECK(skybox->faces.bottom.canonical_uri == "content://custom_sky/sky_bottom.jpg");
            CHECK(skybox->faces.front.canonical_uri == "content://custom_sky/sky_front.jpg");
            CHECK(skybox->faces.back.canonical_uri == "content://custom_sky/sky_back.jpg");
        }

        TEST_CASE("skybox preset builder stores environment authoring parameters") {
            math::Vec3 const sky_color{0.1F, 0.2F, 0.3F};
            math::Vec3 const ground_color{0.4F, 0.5F, 0.6F};

            EntityPreset const            preset = scene::skyboxPreset("Studio Sky")
                                                       .enabled(false)
                                                       .skyColor(sky_color)
                                                       .groundColor(ground_color)
                                                       .diffuseIntensity(0.75F)
                                                       .specularIntensity(0.5F)
                                                       .build();
            scene::SkyboxComponent const *skybox = preset.component<scene::SkyboxComponent>();

            CHECK(preset.name == "Studio Sky");
            CHECK(skybox != nullptr);
            if (skybox == nullptr) {
                return;
            }

            CHECK_FALSE(skybox->enabled);
            CHECK(skybox->sky_color == sky_color);
            CHECK(skybox->ground_color == ground_color);
            CHECK(skybox->diffuse_intensity == 0.75F);
            CHECK(skybox->specular_intensity == 0.5F);
        }

    } // namespace
} // namespace delta::grfx::scene
