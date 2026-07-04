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

        TEST_CASE("editor property handles resolve reflected derived and custom properties") {
            schema_api::SchemaRegistry registry = sceneRegistry();
            scene::World               world{};
            scene::EntityId const      entity = world.createEntity("Handle Test");
            world.setComponent(entity, scene::TransformComponent{});
            world.setComponent(entity, scene::DirectionalLightComponent{});
            world.setComponent(entity, scene::StaticMeshComponent{});

            std::optional<scene::ComponentSchema> const light_schema =
                scene::componentSchema(sceneComponentRegistry(), "scene.directional_light");
            std::optional<scene::ComponentSchema> const transform_schema =
                scene::componentSchema(sceneComponentRegistry(), scene::SceneComponentKind::Transform);
            std::optional<scene::ComponentSchema> const mesh_schema = scene::componentSchema(sceneComponentRegistry(), "scene.static_mesh");
            CHECK(light_schema.has_value());
            CHECK(transform_schema.has_value());
            CHECK(mesh_schema.has_value());
            if (!light_schema.has_value() || !transform_schema.has_value() || !mesh_schema.has_value()) {
                return;
            }

            schema_api::PropertySchema const *intensity =
                findProperty(*light_schema, "scene.directional_light.intensity");
            schema_api::PropertySchema const *rotation =
                findProperty(*transform_schema, "scene.transform.rotation_vector");
            schema_api::PropertySchema const *mesh = findProperty(*mesh_schema, "scene.static_mesh.mesh");
            CHECK(intensity != nullptr);
            CHECK(rotation != nullptr);
            CHECK(mesh != nullptr);
            if (intensity == nullptr || rotation == nullptr || mesh == nullptr) {
                return;
            }

            EditorPropertyPresentation const *intensity_presentation = editorPropertyPresentation(intensity->id);
            EditorPropertyPresentation const *rotation_presentation  = editorPropertyPresentation(rotation->id);
            EditorPropertyPresentation const *mesh_presentation      = editorPropertyPresentation(mesh->id);
            CHECK(intensity_presentation != nullptr);
            CHECK(rotation_presentation != nullptr);
            CHECK(mesh_presentation != nullptr);
            if (intensity_presentation == nullptr || rotation_presentation == nullptr || mesh_presentation == nullptr) {
                return;
            }

            scene::ScenePropertyAccessContext light_access =
                scene::ScenePropertyAccessContext::create(world, entity, light_schema->contract.id, sceneComponentRegistry());
            PropertyHandle intensity_handle =
                resolvePropertyHandle(registry, light_access, *light_schema, *intensity, *intensity_presentation);
            CHECK(intensity_handle.valid());
            schema_api::PropertyValue value;
            CHECK(core::ok(intensity_handle.read(value).status));
            PropertyEditPayload const payload = intensity_handle.makeEditPayload(schema_api::PropertyValue{4.0F});
            CHECK(payload.component_id == "scene.directional_light");
            CHECK(payload.property_id == "scene.directional_light.intensity");
            CHECK(payload.edit_policy == schema_api::PropertyEditPolicy::ReadWrite);

            scene::ScenePropertyAccessContext transform_access =
                scene::ScenePropertyAccessContext::create(world, entity, transform_schema->contract.id, sceneComponentRegistry());
            PropertyHandle rotation_handle =
                resolvePropertyHandle(registry, transform_access, *transform_schema, *rotation, *rotation_presentation);
            CHECK(rotation_handle.valid());
            CHECK(core::ok(rotation_handle.read(value).status));

            scene::ScenePropertyAccessContext mesh_access =
                scene::ScenePropertyAccessContext::create(world, entity, mesh_schema->contract.id, sceneComponentRegistry());
            PropertyHandle mesh_handle =
                resolvePropertyHandle(registry, mesh_access, *mesh_schema, *mesh, *mesh_presentation);
            CHECK(mesh_handle.valid());
            CHECK(core::ok(mesh_handle.read(value).status));
            CHECK(std::get_if<schema_api::AssetRefValue>(&value) != nullptr);
        }

        TEST_CASE("editor property handle reports missing and readonly states") {
            schema_api::SchemaRegistry registry = sceneRegistry();
            scene::World               world{};
            scene::EntityId const      entity = world.createEntity("Readonly Test");

            std::optional<scene::ComponentSchema> const identity_schema =
                scene::componentSchema(sceneComponentRegistry(), scene::SceneComponentKind::Identity);
            CHECK(identity_schema.has_value());
            if (!identity_schema.has_value()) {
                return;
            }

            schema_api::PropertySchema const *guid = findProperty(*identity_schema, "scene.identity.guid");
            schema_api::PropertySchema const *name = findProperty(*identity_schema, "scene.identity.name");
            CHECK(guid != nullptr);
            CHECK(name != nullptr);
            if (guid == nullptr || name == nullptr) {
                return;
            }

            EditorPropertyPresentation const *guid_presentation = editorPropertyPresentation(guid->id);
            EditorPropertyPresentation const *name_presentation = editorPropertyPresentation(name->id);
            CHECK(guid_presentation != nullptr);
            CHECK(name_presentation != nullptr);
            if (guid_presentation == nullptr || name_presentation == nullptr) {
                return;
            }

            scene::ScenePropertyAccessContext access =
                scene::ScenePropertyAccessContext::create(world, entity, identity_schema->contract.id, sceneComponentRegistry());
            PropertyHandle guid_handle =
                resolvePropertyHandle(registry, access, *identity_schema, *guid, *guid_presentation);
            CHECK(guid_handle.valid());
            CHECK(guid_handle.readonly());
            PropertyEditPayload const readonly_payload =
                guid_handle.makeEditPayload(schema_api::PropertyValue{std::string{"bad"}});
            CHECK(readonly_payload.edit_policy == schema_api::PropertyEditPolicy::Readonly);

            schema_api::PropertySchema missing = *name;
            missing.id                         = "scene.identity.missing";
            PropertyHandle missing_handle =
                resolvePropertyHandle(registry, access, *identity_schema, missing, *name_presentation);
            CHECK_FALSE(missing_handle.valid());
            CHECK(missing_handle.status().error().code == schema_api::AccessErrorCode::PropertyNotFound);
        }

        TEST_CASE("editor property edit controller previews commits and cancels through handles") {
            schema_api::SchemaRegistry registry = sceneRegistry();
        }

    } // namespace

} // namespace delta::grfx::editor::imgui
