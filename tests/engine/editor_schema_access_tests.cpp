#include "asset/asset_id.hpp"
#include "camera/projection.hpp"
#include "core/reflection.hpp"
#include "editor/imgui/drag_drop/asset_drag_payload.hpp"
#include "editor/imgui/inspectors/component_inspector_presentation.hpp"
#include "editor/imgui/inspectors/property_binding_resolver.hpp"
#include "editor/imgui/inspectors/property_handle.hpp"
#include "editor/imgui/inspectors/property_schema.hpp"
#include "editor/imgui/inspectors/property_schema_drawer_registry.hpp"
#include "editor/imgui/inspectors/property_schema_edit_controller.hpp"
#include "editor/imgui/inspectors/property_schema_sections.hpp"
#include "math/scalar.hpp"
#include "scene/schema.hpp"
#include "scene/schema_world_adapter.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "editor_property_schema_test_helpers.hpp"
#include "feature/builtin.hpp"
#include "feature/camera/component.hpp"
#include "feature/camera/world_camera.hpp"
#include "feature/directional_light/component.hpp"
#include "feature/skybox/component.hpp"
#include "feature/static_mesh/component.hpp"
#include "schema/property.hpp"
#include "schema/runtime/property_access.hpp"
#include "schema/runtime/registry.hpp"
#include "schema/value.hpp"

namespace delta::grfx::editor::imgui {

    namespace {

        namespace schema_api = delta::grfx::schema;

        using test::findAction;
        using test::findProperty;
        using test::hasAnySceneProperty;
        using test::hasProperty;
        using test::readProperty;
        using test::sceneComponentRegistry;
        using test::sceneRegistry;
        using test::writeProperty;

        TEST_CASE("schema access reads and writes core component properties") {
            std::optional<scene::ComponentSchema> const identity_schema =
                scene::componentSchema(sceneComponentRegistry(), scene::SceneComponentKind::Identity);
            std::optional<scene::ComponentSchema> const transform_schema =
                scene::componentSchema(sceneComponentRegistry(), scene::SceneComponentKind::Transform);
            std::optional<scene::ComponentSchema> const light_schema =
                scene::componentSchema(sceneComponentRegistry(), "scene.directional_light");
            std::optional<scene::ComponentSchema> const mesh_schema   = scene::componentSchema(sceneComponentRegistry(), "scene.static_mesh");
            std::optional<scene::ComponentSchema> const skybox_schema = scene::componentSchema(sceneComponentRegistry(), "scene.skybox");
            CHECK(identity_schema.has_value());
            CHECK(transform_schema.has_value());
            CHECK(light_schema.has_value());
            CHECK(mesh_schema.has_value());
            CHECK(skybox_schema.has_value());
            if (!identity_schema.has_value() || !transform_schema.has_value() || !light_schema.has_value() ||
                !mesh_schema.has_value() || !skybox_schema.has_value()) {
                return;
            }

            scene::IdentityComponent          identity{};
            schema_api::PropertySchema const *name = findProperty(*identity_schema, "scene.identity.name");
            CHECK(name != nullptr);
            if (name == nullptr) {
                return;
            }
            CHECK(core::ok(writeProperty(*identity_schema, *name, identity, std::string{"Main Camera"}).status));
            CHECK(identity.name == "Main Camera");

            scene::TransformComponent         transform{};
            schema_api::PropertySchema const *translation =
                findProperty(*transform_schema, "scene.transform.translation");
            schema_api::PropertySchema const *rotation =
                findProperty(*transform_schema, "scene.transform.rotation_vector");
            CHECK(translation != nullptr);
            CHECK(rotation != nullptr);
            if (translation == nullptr || rotation == nullptr) {
                return;
            }
            CHECK(core::ok(writeProperty(*transform_schema, *translation, transform, schema_api::Vec3Value{1.0F, 2.0F, 3.0F}).status));
            CHECK(transform.translation.x == 1.0F);
            CHECK(transform.translation.y == 2.0F);
            CHECK(transform.translation.z == 3.0F);
            CHECK(core::ok(writeProperty(*transform_schema, *rotation, transform, schema_api::Vec3Value{0.1F, 0.2F, 0.3F}).status));
            schema_api::PropertyValue rotation_value;
            CHECK(core::ok(readProperty(*transform_schema, *rotation, transform, rotation_value).status));
            auto const *rotation_vector = std::get_if<schema_api::Vec3Value>(&rotation_value);
            CHECK(rotation_vector != nullptr);
            if (rotation_vector != nullptr) {
                CHECK(std::fabs(rotation_vector->x - 0.1F) < 0.0001F);
                CHECK(std::fabs(rotation_vector->y - 0.2F) < 0.0001F);
                CHECK(std::fabs(rotation_vector->z - 0.3F) < 0.0001F);
            }

            scene::DirectionalLightComponent  light{};
            schema_api::PropertySchema const *intensity =
                findProperty(*light_schema, "scene.directional_light.intensity");
            schema_api::PropertySchema const *color = findProperty(*light_schema, "scene.directional_light.color");
            CHECK(intensity != nullptr);
            CHECK(color != nullptr);
            if (intensity == nullptr || color == nullptr) {
                return;
            }
            CHECK(core::ok(writeProperty(*light_schema, *intensity, light, 3.5F).status));
            CHECK(light.intensity == 3.5F);
            CHECK(core::ok(writeProperty(*light_schema, *color, light, schema_api::Color3Value{0.2F, 0.3F, 0.4F}).status));
            CHECK(light.color.x == 0.2F);
            CHECK(light.color.y == 0.3F);
            CHECK(light.color.z == 0.4F);

            scene::StaticMeshComponent        mesh{};
            schema_api::PropertySchema const *mesh_asset     = findProperty(*mesh_schema, "scene.static_mesh.mesh");
            schema_api::PropertySchema const *material_asset = findProperty(*mesh_schema, "scene.static_mesh.material");
            CHECK(mesh_asset != nullptr);
            CHECK(material_asset != nullptr);
            if (mesh_asset == nullptr || material_asset == nullptr) {
                return;
            }
            CHECK(core::ok(writeProperty(*mesh_schema, *mesh_asset, mesh, schema_api::AssetRefValue{"content://models/cube.obj", 42U}).status));
            CHECK(mesh.mesh.canonical_uri == "content://models/cube.obj");
            CHECK(mesh.mesh.asset_id == asset::AssetId{42U});
            CHECK(core::ok(writeProperty(*mesh_schema, *material_asset, mesh, schema_api::AssetRefValue{"content://materials/default.material", 43U}).status));
            CHECK(mesh.material.canonical_uri == "content://materials/default.material");
            CHECK(mesh.material.asset_id == asset::AssetId{43U});

            scene::SkyboxComponent            skybox{};
            schema_api::PropertySchema const *skybox_front = findProperty(*skybox_schema, "scene.skybox.front");
            CHECK(skybox_front != nullptr);
            if (skybox_front == nullptr) {
                return;
            }
            CHECK(core::ok(writeProperty(*skybox_schema, *skybox_front, skybox, schema_api::AssetRefValue{"content://skybox/custom_front.jpg", 44U}).status));
            CHECK(skybox.faces.front.canonical_uri == "content://skybox/custom_front.jpg");
            CHECK(skybox.faces.front.asset_id == asset::AssetId{44U});
        }

        TEST_CASE("schema access handles camera projection properties without generic alternatives") {
            std::optional<scene::ComponentSchema> const camera_schema = scene::componentSchema(sceneComponentRegistry(), "scene.camera");
            CHECK(camera_schema.has_value());
            if (!camera_schema.has_value()) {
                return;
            }

            scene::CameraComponent            camera_component{};
            schema_api::PropertySchema const *mode = findProperty(*camera_schema, "scene.camera.projection.mode");
            schema_api::PropertySchema const *fov  = findProperty(*camera_schema, "scene.camera.projection.fov_y");
            schema_api::PropertySchema const *ortho_size =
                findProperty(*camera_schema, "scene.camera.projection.orthographic_size");
            schema_api::PropertySchema const *near_plane =
                findProperty(*camera_schema, "scene.camera.projection.near_plane");
            schema_api::PropertySchema const *far_plane =
                findProperty(*camera_schema, "scene.camera.projection.far_plane");
            schema_api::PropertySchema const *aspect =
                findProperty(*camera_schema, "scene.camera.projection.aspect_ratio");
            CHECK(mode != nullptr);
            CHECK(fov != nullptr);
            CHECK(ortho_size != nullptr);
            CHECK(near_plane != nullptr);
            CHECK(far_plane != nullptr);
            CHECK(aspect != nullptr);
            if (mode == nullptr || fov == nullptr || ortho_size == nullptr || near_plane == nullptr ||
                far_plane == nullptr || aspect == nullptr) {
                return;
            }

            schema_api::PropertyValue value;
            CHECK(core::ok(readProperty(*camera_schema, *mode, camera_component, value).status));
            auto const *mode_value = std::get_if<schema_api::EnumValue>(&value);
            CHECK(mode_value != nullptr);
            if (mode_value != nullptr) {
                CHECK(mode_value->id == "Perspective");
            }

            CHECK(core::ok(writeProperty(*camera_schema, *fov, camera_component, math::radians(75.0F)).status));
            auto const *perspective = std::get_if<camera::PerspectiveProjection>(&camera_component.projection);
            CHECK(perspective != nullptr);
            if (perspective != nullptr) {
                CHECK(math::isNearlyEqual(perspective->vertical_fov_y, math::radians(75.0F)));
            }

            CHECK(core::ok(writeProperty(*camera_schema, *mode, camera_component, schema_api::EnumValue{"Orthographic"}).status));
            CHECK(std::holds_alternative<camera::OrthographicProjection>(camera_component.projection));
            CHECK(core::ok(writeProperty(*camera_schema, *ortho_size, camera_component, 8.0F).status));
            auto const *orthographic = std::get_if<camera::OrthographicProjection>(&camera_component.projection);
            CHECK(orthographic != nullptr);
            if (orthographic != nullptr) {
                CHECK(orthographic->vertical_size == 8.0F);
            }

            CHECK(core::ok(writeProperty(*camera_schema, *near_plane, camera_component, 0.25F).status));
            CHECK(core::ok(writeProperty(*camera_schema, *far_plane, camera_component, 500.0F).status));
            CHECK(core::ok(readProperty(*camera_schema, *aspect, camera_component, value).status));
            CHECK(std::get_if<core::f32>(&value) != nullptr);
        }

        TEST_CASE("schema access reports invalid writes explicitly") {
            std::optional<scene::ComponentSchema> const identity_schema =
                scene::componentSchema(sceneComponentRegistry(), scene::SceneComponentKind::Identity);
            CHECK(identity_schema.has_value());
            if (!identity_schema.has_value()) {
                return;
            }

            scene::IdentityComponent          identity{};
            schema_api::PropertySchema const *name = findProperty(*identity_schema, "scene.identity.name");
            schema_api::PropertySchema const *guid = findProperty(*identity_schema, "scene.identity.guid");
            CHECK(name != nullptr);
            CHECK(guid != nullptr);
            if (name == nullptr || guid == nullptr) {
                return;
            }

            schema_api::PropertyValue          out_value;
            schema_api::PropertyAccessContext  invalid_read_context{};
            schema_api::SchemaOperationOutcome result = schema_api::readProperty(
                identity_schema->contract.type_info,
                *name,
                invalid_read_context,
                out_value
            );
            CHECK(result.status.error().code == schema_api::AccessErrorCode::InvalidObject);

            result = writeProperty(*identity_schema, *guid, identity, std::string{"bad"});
            CHECK(result.status.error().code == schema_api::AccessErrorCode::Readonly);

            result = writeProperty(*identity_schema, *name, identity, true);
            CHECK(result.status.error().code == schema_api::AccessErrorCode::TypeMismatch);

            schema_api::PropertySchema bad_field = *name;
            bad_field.field_path                 = "does_not_exist";
            result                               = writeProperty(*identity_schema, bad_field, identity, std::string{"bad"});
            CHECK(result.status.error().code == schema_api::AccessErrorCode::PropertyNotFound);
        }

    } // namespace

} // namespace delta::grfx::editor::imgui
