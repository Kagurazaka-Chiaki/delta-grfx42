#include "camera/projection.hpp"
#include "core/reflection.hpp"
#include "core/type_id.hpp"
#include "scene/component/hierarchy/component.hpp"
#include "scene/component/registry.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/schema.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "feature/camera/component.hpp"
#include "feature/camera/world_camera.hpp"
#include "feature/directional_light/component.hpp"
#include "feature/model/component.hpp"
#include "feature/point_light/component.hpp"
#include "feature/skybox/component.hpp"
#include "feature/static_mesh/component.hpp"
#include "schema/component.hpp"
#include "schema_test_helpers.hpp"

namespace delta::grfx::scene {

    namespace {

        using test::addOptionalRegistryComponents;
        using test::checkSchemaHasFields;
        using test::checkTypeFieldsAreValid;
        using test::destroyTestDraft;
        using test::sceneEntries;
        using test::sceneRegistry;

        TEST_CASE("scene component schemas are registered for current components") {
            CHECK(componentSchema(sceneRegistry(), SceneComponentKind::Identity).has_value());
            CHECK(componentSchema(sceneRegistry(), SceneComponentKind::Transform).has_value());
            CHECK(componentSchema(sceneRegistry(), SceneComponentKind::Hierarchy).has_value());
            CHECK(componentSchema(sceneRegistry(), "scene.camera").has_value());
            CHECK(componentSchema(sceneRegistry(), "scene.static_mesh").has_value());
            CHECK(componentSchema(sceneRegistry(), "scene.model").has_value());
            CHECK(componentSchema(sceneRegistry(), "scene.directional_light").has_value());
            CHECK(componentSchema(sceneRegistry(), "scene.point_light").has_value());
            CHECK(componentSchema(sceneRegistry(), "scene.skybox").has_value());
        }

        TEST_CASE("scene component registry is the ordered component schema source") {
            std::span<SceneComponentRegistryEntry const> const entries = sceneEntries();
            std::vector<ComponentSchema> const                 schemas = componentSchemas(sceneRegistry());
            constexpr std::array<std::string_view, 9>          expected_order{
                "scene.identity",
                "scene.transform",
                "scene.hierarchy",
                "scene.camera",
                "scene.directional_light",
                "scene.point_light",
                "scene.skybox",
                "scene.static_mesh",
                "scene.model",
            };

            CHECK(entries.size() == expected_order.size());
            CHECK(schemas.size() == expected_order.size());
            if (entries.size() != expected_order.size() || schemas.size() != expected_order.size()) {
                return;
            }

            for (std::size_t index = 0; index < expected_order.size(); ++index) {
                CHECK(entries[index].schema.contract.id == expected_order[index]);
                CHECK(schemas[index].contract.id == expected_order[index]);
                CHECK(entries[index].ops.has != nullptr);
                CHECK(entries[index].ops.removable != nullptr);
                CHECK(entries[index].ops.create_draft != nullptr);
                CHECK(entries[index].ops.commit_draft != nullptr);
            }
        }

        TEST_CASE("scene component registry entries expose solidified component contracts") {
            std::span<SceneComponentRegistryEntry const> const entries = sceneEntries();
            CHECK(entries.size() == 9U);
            if (entries.empty()) {
                return;
            }

            CHECK(entries.front().schema.contract.id == "scene.identity");
            CHECK(entries.front().ops.has != nullptr);
            CHECK(entries.front().ops.removable != nullptr);
            CHECK(entries.front().ops.create_draft != nullptr);
            CHECK(entries.front().ops.commit_draft != nullptr);
        }

        TEST_CASE("scene component registry entry property facet mirrors schema contract") {
            for (SceneComponentRegistryEntry const &entry: sceneEntries()) {
                SceneComponentPropertyFacet const facet = entry.propertyFacet();

                CHECK(facet.properties.data() == entry.schema.contract.properties.data());
                CHECK(facet.properties.size() == entry.schema.contract.properties.size());
                CHECK(facet.actions.data() == entry.schema.contract.actions.data());
                CHECK(facet.actions.size() == entry.schema.contract.actions.size());

                CHECK(entry.properties().data() == facet.properties.data());
                CHECK(entry.properties().size() == facet.properties.size());
                CHECK(entry.actions().data() == facet.actions.data());
                CHECK(entry.actions().size() == facet.actions.size());
            }
        }

        TEST_CASE("scene component registry entry exposes skybox face properties through property facet") {
            SceneComponentRegistryEntry const *skybox = sceneRegistry().findBySchemaId("scene.skybox");
            CHECK(skybox != nullptr);
            if (skybox == nullptr) {
                return;
            }

            SceneComponentPropertyFacet const facet = skybox->propertyFacet();
            CHECK_FALSE(facet.properties.empty());

            auto const has_property = [&facet](std::string_view property_id) {
                return std::ranges::any_of(facet.properties, [property_id](schema::PropertySchema const &property) {
                    return property.id == property_id;
                });
            };

            CHECK(has_property("scene.skybox.right"));
            CHECK(has_property("scene.skybox.left"));
            CHECK(has_property("scene.skybox.top"));
            CHECK(has_property("scene.skybox.bottom"));
            CHECK(has_property("scene.skybox.front"));
            CHECK(has_property("scene.skybox.back"));
        }

        TEST_CASE("scene component registry entry exposes camera actions through property facet") {
            SceneComponentRegistryEntry const *camera = sceneRegistry().findBySchemaId("scene.camera");
            CHECK(camera != nullptr);
            if (camera == nullptr) {
                return;
            }

            SceneComponentPropertyFacet const facet = camera->propertyFacet();
            CHECK(facet.actions.data() == camera->schema.contract.actions.data());
            CHECK(facet.actions.size() == camera->schema.contract.actions.size());
            CHECK(facet.actions.size() == 1U);
            if (facet.actions.empty()) {
                return;
            }
            CHECK(facet.actions.front().id == "scene.camera.reset");
        }

        TEST_CASE("scene component registry supports kind and schema id lookup") {
            SceneComponentRegistryEntry const *skybox = sceneRegistry().findBySchemaId("scene.skybox");
            CHECK(skybox != nullptr);
            if (skybox == nullptr) {
                return;
            }

            CHECK(skybox->schema.contract.id == "scene.skybox");
            CHECK(sceneRegistry().findBySchemaId("scene.skybox") == skybox);
            CHECK(sceneRegistry().findBySchemaId("scene.unknown") == nullptr);
        }

        TEST_CASE("scene component registry creates drafts for current components") {
            World world{};
            (void) scene::ensureMainCamera(world);
            EntityId const entity = scene::findMainCameraEntity(world);
            addOptionalRegistryComponents(world, entity);

            for (SceneComponentRegistryEntry const &entry: sceneEntries()) {
                CHECK(entry.ops.create_draft != nullptr);
                if (entry.ops.create_draft == nullptr) {
                    return;
                }

                SceneComponentDraft draft = entry.ops.create_draft(world, entity);
                CHECK(draft.object != nullptr);
                CHECK(draft.type_id == entry.schema.contract.type_info.id);
            }
        }

        TEST_CASE("camera feature registration keeps aggregate camera presence semantics") {
            World world{};
            (void) scene::ensureMainCamera(world);
            EntityId const entity = world.createEntity("ProjectionOnly");
            world.setComponent(entity, scene::CameraComponent{});

            CHECK(world.hasComponent<delta::grfx::scene::CameraComponent>(entity));
            CHECK_FALSE(scene::hasCamera(world, entity));
            CHECK_FALSE(hasSceneComponent(world, entity, sceneRegistry(), "scene.camera"));

            world.setComponent(entity, TransformComponent{});

            CHECK(scene::hasCamera(world, entity));
            CHECK(hasSceneComponent(world, entity, sceneRegistry(), "scene.camera"));
        }

        TEST_CASE("scene component registry commits drafts for current components") {
            World world{};
            (void) scene::ensureMainCamera(world);
            EntityId const entity = scene::findMainCameraEntity(world);
            addOptionalRegistryComponents(world, entity);

            for (SceneComponentRegistryEntry const &entry: sceneEntries()) {
                CHECK(entry.ops.create_draft != nullptr);
                CHECK(entry.ops.commit_draft != nullptr);
                if (entry.ops.create_draft == nullptr || entry.ops.commit_draft == nullptr) {
                    return;
                }

                SceneComponentDraft draft = entry.ops.create_draft(world, entity);
                CHECK(draft.object != nullptr);
                if (draft.object == nullptr) {
                    return;
                }

                if (entry.schema.contract.id == "scene.identity") {
                    static_cast<IdentityComponent *>(draft.object)->name = "Draft Identity";
                } else if (entry.schema.contract.id == "scene.hierarchy") {
                    static_cast<HierarchyComponent *>(draft.object)->parent = std::nullopt;
                } else if (entry.schema.contract.id == "scene.transform") {
                    static_cast<TransformComponent *>(draft.object)->translation = math::Vec3{3.0F, 4.0F, 5.0F};
                } else if (entry.schema.contract.id == "scene.camera") {
                    camera::setFarPlane(static_cast<scene::CameraComponent *>(draft.object)->projection, 321.0F);
                } else if (entry.schema.contract.id == "scene.static_mesh") {
                    static_cast<scene::StaticMeshComponent *>(draft.object)->enabled = false;
                } else if (entry.schema.contract.id == "scene.model") {
                    static_cast<scene::ModelComponent *>(draft.object)->scene = 3U;
                } else if (entry.schema.contract.id == "scene.directional_light") {
                    static_cast<scene::DirectionalLightComponent *>(draft.object)->intensity = 6.0F;
                } else if (entry.schema.contract.id == "scene.skybox") {
                    static_cast<scene::SkyboxComponent *>(draft.object)->diffuse_intensity = 0.125F;
                } else if (entry.schema.contract.id == "scene.point_light") {
                    static_cast<scene::PointLightComponent *>(draft.object)->range = 12.0F;
                }

                schema::AccessStatus const commit_status = entry.ops.commit_draft(world, entity, draft);
                CHECK(core::ok(commit_status));
            }

            CHECK(world.component<delta::grfx::scene::IdentityComponent>(entity).name == "Draft Identity");
            CHECK(world.component<delta::grfx::scene::TransformComponent>(entity).translation == math::Vec3{3.0F, 4.0F, 5.0F});
            CHECK(camera::farPlane(world.component<delta::grfx::scene::CameraComponent>(entity).projection) == doctest::Approx(321.0F));
            CHECK_FALSE(world.component<delta::grfx::scene::StaticMeshComponent>(entity).enabled);
            CHECK(world.component<delta::grfx::scene::ModelComponent>(entity).scene == 3U);
            CHECK(world.component<delta::grfx::scene::DirectionalLightComponent>(entity).intensity == doctest::Approx(6.0F));
            CHECK(world.component<scene::PointLightComponent>(entity).range == doctest::Approx(12.0F));
            CHECK(world.component<delta::grfx::scene::SkyboxComponent>(entity).diffuse_intensity == doctest::Approx(0.125F));
        }

        TEST_CASE("scene component registry rejects missing and mismatched drafts") {
            World world{};
            (void) scene::ensureMainCamera(world);
            EntityId const entity = scene::findMainCameraEntity(world);

            SceneComponentRegistryEntry const *identity = sceneRegistry().find(SceneComponentKind::Identity);
            CHECK(identity != nullptr);
            if (identity == nullptr || identity->ops.commit_draft == nullptr) {
                return;
            }

            SceneComponentDraft        empty_draft{};
            schema::AccessStatus const empty_status = identity->ops.commit_draft(world, entity, empty_draft);
            CHECK_FALSE(core::ok(empty_status));
            CHECK(empty_status.error().code == schema::AccessErrorCode::ValidationFailed);

            SceneComponentDraft wrong_draft{
                new TransformComponent{},
                core::typeId<TransformComponent>(),
                destroyTestDraft<TransformComponent>,
            };
            schema::AccessStatus const wrong_status = identity->ops.commit_draft(world, entity, wrong_draft);
            CHECK_FALSE(core::ok(wrong_status));
            CHECK(wrong_status.error().code == schema::AccessErrorCode::ValidationFailed);
        }

        TEST_CASE("scene component schemas expose stable display names") {
            CHECK(componentKindName(sceneRegistry(), SceneComponentKind::Identity) == "Identity");
            CHECK(componentKindName(sceneRegistry(), SceneComponentKind::Transform) == "Transform");
            CHECK(componentKindName(sceneRegistry(), SceneComponentKind::Hierarchy) == "Hierarchy");
            CHECK(componentSchema(sceneRegistry(), "scene.camera")->contract.label == "Camera");
            CHECK(componentSchema(sceneRegistry(), "scene.static_mesh")->contract.label == "Static Mesh");
            CHECK(componentSchema(sceneRegistry(), "scene.model")->contract.label == "Model");
            CHECK(componentSchema(sceneRegistry(), "scene.directional_light")->contract.label == "Directional Light");
            CHECK(componentSchema(sceneRegistry(), "scene.skybox")->contract.label == "Skybox");
            std::optional<ComponentSchema> const point_light = componentSchema(sceneRegistry(), "scene.point_light");
            CHECK(point_light.has_value());
            if (point_light.has_value()) {
                CHECK(point_light->contract.label == "Point Light");
            }
        }

        TEST_CASE("scene component schemas use real component type ids") {
            std::optional<ComponentSchema> const identity    = componentSchema(sceneRegistry(), SceneComponentKind::Identity);
            std::optional<ComponentSchema> const transform   = componentSchema(sceneRegistry(), SceneComponentKind::Transform);
            std::optional<ComponentSchema> const hierarchy   = componentSchema(sceneRegistry(), SceneComponentKind::Hierarchy);
            std::optional<ComponentSchema> const camera      = componentSchema(sceneRegistry(), "scene.camera");
            std::optional<ComponentSchema> const static_mesh = componentSchema(sceneRegistry(), "scene.static_mesh");
            std::optional<ComponentSchema> const model       = componentSchema(sceneRegistry(), "scene.model");
            std::optional<ComponentSchema> const directional_light =
                componentSchema(sceneRegistry(), "scene.directional_light");
            std::optional<ComponentSchema> const point_light = componentSchema(sceneRegistry(), "scene.point_light");
            std::optional<ComponentSchema> const skybox      = componentSchema(sceneRegistry(), "scene.skybox");

            CHECK(identity.has_value());
            CHECK(transform.has_value());
            CHECK(hierarchy.has_value());
            CHECK(camera.has_value());
            CHECK(static_mesh.has_value());
            CHECK(model.has_value());
            CHECK(directional_light.has_value());
            CHECK(point_light.has_value());
            CHECK(skybox.has_value());
            if (!identity.has_value() || !transform.has_value() || !hierarchy.has_value() || !camera.has_value() ||
                !static_mesh.has_value() || !model.has_value() || !directional_light.has_value() ||
                !point_light.has_value() || !skybox.has_value()) {
                return;
            }

            CHECK(identity->contract.type_info.id == core::typeId<IdentityComponent>());
            CHECK(transform->contract.type_info.id == core::typeId<TransformComponent>());
            CHECK(hierarchy->contract.type_info.id == core::typeId<HierarchyComponent>());
            CHECK(camera->contract.type_info.id == core::typeId<scene::CameraComponent>());
            CHECK(static_mesh->contract.type_info.id == core::typeId<scene::StaticMeshComponent>());
            CHECK(model->contract.type_info.id == core::typeId<scene::ModelComponent>());
            CHECK(directional_light->contract.type_info.id == core::typeId<scene::DirectionalLightComponent>());
            CHECK(point_light->contract.type_info.id == core::typeId<scene::PointLightComponent>());
            CHECK(skybox->contract.type_info.id == core::typeId<scene::SkyboxComponent>());
        }

        TEST_CASE("scene component schemas expose reflected component fields") {
            checkSchemaHasFields(SceneComponentKind::Identity, {"guid", "name", "stable_path"});
            checkSchemaHasFields(SceneComponentKind::Transform, {"translation", "rotation", "scale"});
            checkSchemaHasFields(SceneComponentKind::Hierarchy, {"parent"});
            checkSchemaHasFields("scene.camera", {"projection"});
            checkSchemaHasFields("scene.static_mesh", {"enabled", "mesh", "material", "material_overrides"});
            checkSchemaHasFields("scene.model", {"enabled", "model", "scene"});
            checkSchemaHasFields("scene.directional_light", {"enabled", "color", "intensity"});
            checkSchemaHasFields("scene.point_light", {"enabled", "color", "intensity", "range"});
            checkSchemaHasFields(
                "scene.skybox",
                {"enabled", "faces", "sky_color", "ground_color", "diffuse_intensity", "specular_intensity"}
            );
        }

        TEST_CASE("scene dependent asset ref types expose reflected fields") {
            core::TypeInfo const asset_id = core::typeInfo<asset::AssetId>();
            checkTypeFieldsAreValid(asset_id);
            CHECK(core::hasField(asset_id, "value"));

            core::TypeInfo const mesh_ref = core::typeInfo<asset::mesh::StaticMeshAssetRef>();
            checkTypeFieldsAreValid(mesh_ref);
            CHECK(core::hasField(mesh_ref, "kind"));
            CHECK(core::hasField(mesh_ref, "builtin"));
            CHECK(core::hasField(mesh_ref, "source_space"));
            CHECK(core::hasField(mesh_ref, "target_space"));
            CHECK(core::hasField(mesh_ref, "asset_id"));
            CHECK(core::hasField(mesh_ref, "canonical_uri"));

            core::TypeInfo const material_ref = core::typeInfo<asset::material::MaterialAssetRef>();
            checkTypeFieldsAreValid(material_ref);
            CHECK(core::hasField(material_ref, "asset_id"));
            CHECK(core::hasField(material_ref, "canonical_uri"));

            core::TypeInfo const model_ref = core::typeInfo<asset::model::ModelAssetRef>();
            checkTypeFieldsAreValid(model_ref);
            CHECK(core::hasField(model_ref, "asset_id"));
            CHECK(core::hasField(model_ref, "canonical_uri"));

            core::TypeInfo const texture_ref = core::typeInfo<asset::texture::TextureAssetRef>();
            checkTypeFieldsAreValid(texture_ref);
            CHECK(core::hasField(texture_ref, "asset_id"));
            CHECK(core::hasField(texture_ref, "canonical_uri"));
            CHECK(core::hasField(texture_ref, "v_origin"));
        }

        TEST_CASE("camera projection alternatives expose reflected fields") {
            core::TypeInfo const perspective = core::typeInfo<camera::PerspectiveProjection>();
            checkTypeFieldsAreValid(perspective);
            CHECK(core::hasField(perspective, "vertical_fov_y"));
            CHECK(core::hasField(perspective, "aspect_ratio"));
            CHECK(core::hasField(perspective, "near_plane"));
            CHECK(core::hasField(perspective, "far_plane"));

            core::TypeInfo const orthographic = core::typeInfo<camera::OrthographicProjection>();
            checkTypeFieldsAreValid(orthographic);
            CHECK(core::hasField(orthographic, "vertical_size"));
            CHECK(core::hasField(orthographic, "aspect_ratio"));
            CHECK(core::hasField(orthographic, "near_plane"));
            CHECK(core::hasField(orthographic, "far_plane"));
        }

    } // namespace

} // namespace delta::grfx::scene
