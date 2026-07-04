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

        TEST_CASE("scene component schemas expose current inspector property set") {
            std::optional<scene::ComponentSchema> const identity =
                scene::componentSchema(sceneComponentRegistry(), scene::SceneComponentKind::Identity);
            std::optional<scene::ComponentSchema> const transform =
                scene::componentSchema(sceneComponentRegistry(), scene::SceneComponentKind::Transform);
            std::optional<scene::ComponentSchema> const camera = scene::componentSchema(sceneComponentRegistry(), "scene.camera");
            std::optional<scene::ComponentSchema> const directional_light =
                scene::componentSchema(sceneComponentRegistry(), "scene.directional_light");
            std::optional<scene::ComponentSchema> const static_mesh = scene::componentSchema(sceneComponentRegistry(), "scene.static_mesh");

            CHECK(identity.has_value());
            CHECK(transform.has_value());
            CHECK(camera.has_value());
            CHECK(directional_light.has_value());
            CHECK(static_mesh.has_value());
            if (!identity.has_value() || !transform.has_value() || !camera.has_value() ||
                !directional_light.has_value() || !static_mesh.has_value()) {
                return;
            }

            CHECK(hasProperty(*identity, "scene.identity.name"));
            CHECK(hasProperty(*identity, "scene.identity.stable_path"));
            CHECK(hasProperty(*identity, "scene.identity.guid"));
            CHECK(hasProperty(*transform, "scene.transform.translation"));
            CHECK(hasProperty(*transform, "scene.transform.rotation_vector"));
            CHECK(hasProperty(*transform, "scene.transform.scale"));
            CHECK(hasProperty(*camera, "scene.camera.projection.mode"));
            CHECK(hasProperty(*camera, "scene.camera.projection.fov_y"));
            CHECK(hasProperty(*camera, "scene.camera.projection.orthographic_size"));
            CHECK(hasProperty(*camera, "scene.camera.projection.near_plane"));
            CHECK(hasProperty(*camera, "scene.camera.projection.far_plane"));
            CHECK(hasProperty(*camera, "scene.camera.projection.aspect_ratio"));
            CHECK(findAction(*camera, "scene.camera.reset") != nullptr);
            if (schema_api::ActionSchema const *reset_action = findAction(*camera, "scene.camera.reset");
                reset_action != nullptr) {
                CHECK(reset_action->command_id == "scene.camera.reset");
            }
            CHECK(hasProperty(*directional_light, "scene.directional_light.enabled"));
            CHECK(hasProperty(*directional_light, "scene.directional_light.color"));
            CHECK(hasProperty(*directional_light, "scene.directional_light.intensity"));
            CHECK(hasProperty(*static_mesh, "scene.static_mesh.enabled"));
            CHECK(hasProperty(*static_mesh, "scene.static_mesh.mesh"));
            CHECK(hasProperty(*static_mesh, "scene.static_mesh.material"));
        }

        TEST_CASE("editor asset ref presentation carries drag payload types") {
            std::optional<scene::ComponentSchema> const static_mesh = scene::componentSchema(sceneComponentRegistry(), "scene.static_mesh");
            CHECK(static_mesh.has_value());
            if (!static_mesh.has_value()) {
                return;
            }

            schema_api::PropertySchema const *mesh_asset = findProperty(*static_mesh, "scene.static_mesh.mesh");
            schema_api::PropertySchema const *material_asset =
                findProperty(*static_mesh, "scene.static_mesh.material");
            CHECK(mesh_asset != nullptr);
            CHECK(material_asset != nullptr);
            if (mesh_asset == nullptr || material_asset == nullptr) {
                return;
            }

            CHECK(mesh_asset->value_kind == schema_api::PropertyValueKind::AssetRef);
            CHECK(material_asset->value_kind == schema_api::PropertyValueKind::AssetRef);

            EditorPropertyPresentation const *mesh_presentation     = editorPropertyPresentation(mesh_asset->id);
            EditorPropertyPresentation const *material_presentation = editorPropertyPresentation(material_asset->id);
            CHECK(mesh_presentation != nullptr);
            CHECK(material_presentation != nullptr);
            if (mesh_presentation == nullptr || material_presentation == nullptr) {
                return;
            }

            CHECK(mesh_presentation->asset_ref.has_value());
            CHECK(material_presentation->asset_ref.has_value());
            if (!mesh_presentation->asset_ref.has_value() || !material_presentation->asset_ref.has_value()) {
                return;
            }
            CHECK(mesh_presentation->asset_ref->accepted_payload_type == kAssetStaticMeshUriPayloadType);
            CHECK(material_presentation->asset_ref->accepted_payload_type == kAssetMaterialUriPayloadType);
        }

        TEST_CASE("skybox editor presentation enables toggles and texture face drops") {
            std::optional<scene::ComponentSchema> const skybox = scene::componentSchema(sceneComponentRegistry(), "scene.skybox");
            CHECK(skybox.has_value());
            if (!skybox.has_value()) {
                return;
            }

            schema_api::PropertySchema const *enabled = findProperty(*skybox, "scene.skybox.enabled");
            schema_api::PropertySchema const *front   = findProperty(*skybox, "scene.skybox.front");
            CHECK(enabled != nullptr);
            CHECK(front != nullptr);
            if (enabled == nullptr || front == nullptr) {
                return;
            }

            EditorPropertyPresentation const *enabled_presentation = editorPropertyPresentation(enabled->id);
            EditorPropertyPresentation const *front_presentation   = editorPropertyPresentation(front->id);
            CHECK(enabled_presentation != nullptr);
            CHECK(front_presentation != nullptr);
            if (enabled_presentation == nullptr || front_presentation == nullptr) {
                return;
            }

            CHECK(enabled_presentation->commit_mode == EditorPropertyCommitMode::Immediate);
            CHECK(front_presentation->commit_mode == EditorPropertyCommitMode::DropCommit);
            CHECK(front_presentation->asset_ref.has_value());
            if (front_presentation->asset_ref.has_value()) {
                CHECK(front_presentation->asset_ref->accepted_payload_type == kAssetTextureUriPayloadType);
            }
        }

        TEST_CASE("scene property and action ids are unique and non-empty") {
            for (scene::ComponentSchema const &component_schema: scene::componentSchemas(sceneComponentRegistry())) {
                CHECK_FALSE(component_schema.contract.properties.empty());
                for (std::size_t index = 0; index < component_schema.contract.properties.size(); ++index) {
                    schema_api::PropertySchema const &property = component_schema.contract.properties[index];
                    CHECK_FALSE(property.id.empty());
                    for (std::size_t other = index + 1U; other < component_schema.contract.properties.size(); ++other) {
                        CHECK(property.id != component_schema.contract.properties[other].id);
                    }
                    for (schema_api::ActionSchema const &action: component_schema.contract.actions) {
                        CHECK(property.id != action.id);
                    }
                }

                for (std::size_t index = 0; index < component_schema.contract.actions.size(); ++index) {
                    schema_api::ActionSchema const &action = component_schema.contract.actions[index];
                    CHECK_FALSE(action.id.empty());
                    for (std::size_t other = index + 1U; other < component_schema.contract.actions.size(); ++other) {
                        CHECK(action.id != component_schema.contract.actions[other].id);
                    }
                }
            }
        }

        TEST_CASE("schema properties use reflected fields or explicit accessors") {
            for (scene::ComponentSchema const &component_schema: scene::componentSchemas(sceneComponentRegistry())) {
                for (schema_api::PropertySchema const &property: component_schema.contract.properties) {
                    if (property.binding_kind == schema_api::PropertyBindingKind::ReflectedPath) {
                        CHECK_FALSE(property.field_path.empty());
                        CHECK(core::hasField(component_schema.contract.type_info, property.field_path));
                        continue;
                    }

                    bool const is_explicit_accessor_property =
                        property.binding_kind == schema_api::PropertyBindingKind::Derived ||
                        property.binding_kind == schema_api::PropertyBindingKind::Custom;
                    CHECK(is_explicit_accessor_property);
                    CHECK(property.accessor.read != nullptr);
                    if (property.edit_policy == schema_api::PropertyEditPolicy::ReadWrite) {
                        CHECK(property.accessor.write != nullptr);
                    }
                }
            }
        }

        TEST_CASE("editor presentation overlay targets schema properties and actions") {
            for (EditorPropertyPresentation const &presentation: editorPropertyPresentations()) {
                CHECK_FALSE(presentation.id.empty());
                CHECK(hasAnySceneProperty(presentation.id));
            }

            EditorPropertyPresentation const *fov = editorPropertyPresentation("scene.camera.projection.fov_y");
            CHECK(fov != nullptr);
            if (fov == nullptr) {
                return;
            }
            CHECK(fov->float_display_mode == EditorFloatDisplayMode::RadiansAsDegrees);
            CHECK(editorPropertyPresentation("scene.camera.reset") == nullptr);
        }

        TEST_CASE("editor component presentation derives default inspector order from registry") {
            CHECK(editorComponentPresentations().empty());

            int const identity_order =
                editorComponentPresentationOrder(sceneComponentRegistry(), scene::SceneComponentKind::Identity);
            int const transform_order =
                editorComponentPresentationOrder(sceneComponentRegistry(), scene::SceneComponentKind::Transform);
            int const extension_order =
                editorComponentPresentationOrder(sceneComponentRegistry(), scene::SceneComponentKind::Extension);

            CHECK(identity_order < transform_order);
            CHECK(transform_order < extension_order);
            CHECK(editorComponentPresentation(scene::SceneComponentKind::Identity) == nullptr);
            CHECK(editorComponentPresentation(scene::SceneComponentKind::Transform) == nullptr);
            CHECK(editorComponentPresentation(scene::SceneComponentKind::Extension) == nullptr);
        }

        TEST_CASE("editor component presentation sorts component summaries") {
            std::vector<scene::ComponentSummary> components{
                scene::ComponentSummary{
                                        .kind         = scene::SceneComponentKind::Extension,
                                        .schema_id    = "scene.skybox",
                                        .type_id      = {},
                                        .display_name = "Skybox"     },
                scene::ComponentSummary{
                                        .kind         = scene::SceneComponentKind::Extension,
                                        .schema_id    = "scene.point_light",
                                        .type_id      = {},
                                        .display_name = "Point Light"},
                scene::ComponentSummary{
                                        .kind         = scene::SceneComponentKind::Extension,
                                        .schema_id    = "scene.static_mesh",
                                        .type_id      = {},
                                        .display_name = "Static Mesh"},
                scene::ComponentSummary{
                                        .kind         = scene::SceneComponentKind::Identity,
                                        .schema_id    = "scene.identity",
                                        .type_id      = {},
                                        .display_name = "Identity"   },
                scene::ComponentSummary{
                                        .kind         = scene::SceneComponentKind::Extension,
                                        .schema_id    = "scene.camera",
                                        .type_id      = {},
                                        .display_name = "Camera"     },
                scene::ComponentSummary{
                                        .kind         = scene::SceneComponentKind::Transform,
                                        .schema_id    = "scene.transform",
                                        .type_id      = {},
                                        .display_name = "Transform"  },
            };

            sortEditorComponentSummaries(components, sceneComponentRegistry());

            CHECK(components[0].schema_id == "scene.identity");
            CHECK(components[1].schema_id == "scene.transform");
            CHECK(components[2].schema_id == "scene.camera");
            CHECK(components[3].schema_id == "scene.point_light");
            CHECK(components[4].schema_id == "scene.skybox");
            CHECK(components[5].schema_id == "scene.static_mesh");
        }

        TEST_CASE("editor property presentation fallback derives commit behavior from schema") {
            auto presentation_for = [](schema_api::PropertyValueKind  kind,
                                       schema_api::PropertyUiControl  control,
                                       schema_api::PropertyEditPolicy edit_policy =
                                           schema_api::PropertyEditPolicy::ReadWrite) {
                schema_api::PropertySchema property{};
                property.id          = "test.fallback";
                property.value_kind  = kind;
                property.edit_policy = edit_policy;
                property.ui.control  = control;
                return editorPropertyPresentationFor(property);
            };

            CHECK(
                presentation_for(schema_api::PropertyValueKind::Bool, schema_api::PropertyUiControl::Checkbox)
                    .commit_mode == EditorPropertyCommitMode::Immediate
            );
            CHECK(
                presentation_for(schema_api::PropertyValueKind::Float, schema_api::PropertyUiControl::DragFloat)
                    .commit_mode == EditorPropertyCommitMode::DragCommit
            );
            CHECK(
                presentation_for(schema_api::PropertyValueKind::Vec3, schema_api::PropertyUiControl::DragVec3)
                    .commit_mode == EditorPropertyCommitMode::DragCommit
            );
            CHECK(
                presentation_for(schema_api::PropertyValueKind::Color3, schema_api::PropertyUiControl::ColorPicker)
                    .commit_mode == EditorPropertyCommitMode::DragCommit
            );
            CHECK(
                presentation_for(schema_api::PropertyValueKind::String, schema_api::PropertyUiControl::TextBox)
                    .commit_mode == EditorPropertyCommitMode::TextCommit
            );
            CHECK(
                presentation_for(schema_api::PropertyValueKind::Enum, schema_api::PropertyUiControl::ComboBox)
                    .commit_mode == EditorPropertyCommitMode::Immediate
            );
            CHECK(
                presentation_for(
                    schema_api::PropertyValueKind::Float,
                    schema_api::PropertyUiControl::DragFloat,
                    schema_api::PropertyEditPolicy::Readonly
                )
                    .commit_mode == EditorPropertyCommitMode::Readonly
            );
            CHECK(
                presentation_for(schema_api::PropertyValueKind::Text, schema_api::PropertyUiControl::TextValue)
                    .commit_mode == EditorPropertyCommitMode::Readonly
            );
        }

        TEST_CASE("editor property presentation fallback derives asset drop metadata") {
            auto asset_presentation = [](std::string_view asset_type) {
                schema_api::PropertySchema property{};
                property.id                          = "test.asset";
                property.value_kind                  = schema_api::PropertyValueKind::AssetRef;
                property.asset_constraint.asset_type = asset_type;
                property.ui.control                  = schema_api::PropertyUiControl::AssetPicker;
                return editorPropertyPresentationFor(property);
            };

            EditorPropertyPresentation const mesh = asset_presentation("StaticMesh");
            CHECK(mesh.commit_mode == EditorPropertyCommitMode::DropCommit);
            CHECK(mesh.asset_ref.has_value());
            if (mesh.asset_ref.has_value()) {
                CHECK(mesh.asset_ref->accepted_payload_type == kAssetStaticMeshUriPayloadType);
            }

            EditorPropertyPresentation const model = asset_presentation("Model");
            CHECK(model.commit_mode == EditorPropertyCommitMode::DropCommit);
            CHECK(model.asset_ref.has_value());
            if (model.asset_ref.has_value()) {
                CHECK(model.asset_ref->accepted_payload_type == kAssetModelUriPayloadType);
            }

            EditorPropertyPresentation const material = asset_presentation("Material");
            CHECK(material.asset_ref.has_value());
            if (material.asset_ref.has_value()) {
                CHECK(material.asset_ref->accepted_payload_type == kAssetMaterialUriPayloadType);
            }

            EditorPropertyPresentation const texture = asset_presentation("Texture");
            CHECK(texture.asset_ref.has_value());
            if (texture.asset_ref.has_value()) {
                CHECK(texture.asset_ref->accepted_payload_type == kAssetTextureUriPayloadType);
            }
        }

        TEST_CASE("explicit editor property presentation overrides fallback") {
            std::optional<scene::ComponentSchema> const camera = scene::componentSchema(sceneComponentRegistry(), "scene.camera");
            std::optional<scene::ComponentSchema> const skybox = scene::componentSchema(sceneComponentRegistry(), "scene.skybox");
            CHECK(camera.has_value());
            CHECK(skybox.has_value());
            if (!camera.has_value() || !skybox.has_value()) {
                return;
            }

            schema_api::PropertySchema const *fov   = findProperty(*camera, "scene.camera.projection.fov_y");
            schema_api::PropertySchema const *front = findProperty(*skybox, "scene.skybox.front");
            CHECK(fov != nullptr);
            CHECK(front != nullptr);
            if (fov == nullptr || front == nullptr) {
                return;
            }

            EditorPropertyPresentation const fov_presentation = editorPropertyPresentationFor(*fov);
            CHECK(fov_presentation.float_display_mode == EditorFloatDisplayMode::RadiansAsDegrees);
            CHECK(fov_presentation.minimum == 15.0F);
            CHECK(fov_presentation.maximum == 120.0F);

            EditorPropertyPresentation const front_presentation = editorPropertyPresentationFor(*front);
            CHECK(front_presentation.commit_mode == EditorPropertyCommitMode::DropCommit);
            CHECK(front_presentation.asset_ref.has_value());
            if (front_presentation.asset_ref.has_value()) {
                CHECK(front_presentation.asset_ref->accepted_payload_type == kAssetTextureUriPayloadType);
            }
        }

        TEST_CASE("editor custom inspector section registry contains static mesh section") {
            bool found_static_mesh_section = false;
            for (EditorCustomInspectorSectionDesc const &section: editorCustomInspectorSections()) {
                CHECK_FALSE(section.id.empty());
                CHECK(section.draw != nullptr);
                if (section.component_id == "scene.static_mesh") {
                    found_static_mesh_section = true;
                    CHECK(section.id == "editor.static_mesh.material_override");
                }
            }
            CHECK(found_static_mesh_section);
        }

    } // namespace

} // namespace delta::grfx::editor::imgui
