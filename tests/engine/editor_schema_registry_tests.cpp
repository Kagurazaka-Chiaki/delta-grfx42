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

        TEST_CASE("schema registry registers scene schemas and resolves entries") {
            schema_api::SchemaRegistry registry = sceneRegistry();

            CHECK(registry.findComponent("scene.identity") != nullptr);
            CHECK(registry.findComponent("scene.transform") != nullptr);
            CHECK(registry.findComponent("scene.camera") != nullptr);
            CHECK(registry.findComponent("scene.static_mesh") != nullptr);
            CHECK(registry.findComponent("scene.model") != nullptr);
            CHECK(registry.findComponent("scene.directional_light") != nullptr);
            CHECK(registry.findComponent("scene.skybox") != nullptr);

            CHECK(registry.findProperty("scene.transform", "scene.transform.translation") != nullptr);
            CHECK(registry.findProperty("scene.directional_light", "scene.directional_light.intensity") != nullptr);
            CHECK(registry.findProperty("scene.skybox", "scene.skybox.front") != nullptr);
            CHECK(registry.findAction("scene.camera", "scene.camera.reset") != nullptr);

            for (EditorPropertyPresentation const &presentation: editorPropertyPresentations()) {
                bool const has_property = registry.findProperty("scene.identity", presentation.id) != nullptr ||
                                          registry.findProperty("scene.transform", presentation.id) != nullptr ||
                                          registry.findProperty("scene.camera", presentation.id) != nullptr ||
                                          registry.findProperty("scene.static_mesh", presentation.id) != nullptr ||
                                          registry.findProperty("scene.model", presentation.id) != nullptr ||
                                          registry.findProperty("scene.directional_light", presentation.id) != nullptr ||
                                          registry.findProperty("scene.skybox", presentation.id) != nullptr;
                CHECK(has_property);
            }
        }

        TEST_CASE("schema registry reads writes and exposes command actions") {
            schema_api::SchemaRegistry registry = sceneRegistry();

            scene::DirectionalLightComponent  light{};
            schema_api::PropertyAccessContext light_context{
                .read_object  = {&light},
                .write_object = {&light},
            };
            CHECK(
                core::ok(registry.writeProperty(
                                     "scene.directional_light",
                                     "scene.directional_light.intensity",
                                     light_context,
                                     schema_api::PropertyValue{2.5F}
                )
                             .status)
            );
            CHECK(light.intensity == 2.5F);

            schema_api::PropertyValue value;
            CHECK(
                core::ok(registry.readProperty(
                                     "scene.directional_light",
                                     "scene.directional_light.intensity",
                                     light_context,
                                     value
                )
                             .status)
            );
            auto const *intensity = std::get_if<core::f32>(&value);
            CHECK(intensity != nullptr);
            if (intensity != nullptr) {
                CHECK(*intensity == 2.5F);
            }

            scene::CameraComponent            camera_component{};
            schema_api::PropertyAccessContext camera_context{
                .read_object  = {&camera_component},
                .write_object = {&camera_component},
            };
            CHECK(
                registry.invokeAction("scene.camera", "scene.camera.reset", camera_context).status.error().code ==
                schema_api::AccessErrorCode::Unsupported
            );
            schema_api::ActionSchema const *reset_action = registry.findAction("scene.camera", "scene.camera.reset");
            CHECK(reset_action != nullptr);
            if (reset_action != nullptr) {
                CHECK(reset_action->command_id == "scene.camera.reset");
            }
        }

        TEST_CASE("schema registry rejects invalid registrations") {
            schema_api::SchemaRegistry registry;
            CHECK(scene::componentSchema(sceneComponentRegistry(), scene::SceneComponentKind::Transform).has_value());
            std::optional<scene::ComponentSchema> const transform =
                scene::componentSchema(sceneComponentRegistry(), scene::SceneComponentKind::Transform);
            if (!transform.has_value()) {
                return;
            }

            CHECK(core::ok(registry.registerComponent(transform->contract)));
            CHECK(registry.registerComponent(transform->contract).error().code == schema_api::AccessErrorCode::ValidationFailed);

            schema_api::ComponentSchema empty_id = transform->contract;
            empty_id.id                          = {};
            CHECK(registry.registerComponent(empty_id).error().code == schema_api::AccessErrorCode::ValidationFailed);

            std::array<schema_api::PropertySchema, 2> duplicate_properties{
                transform->contract.properties[0],
                transform->contract.properties[0],
            };
            schema_api::ComponentSchema duplicate_property = transform->contract;
            duplicate_property.id                          = "scene.duplicate_properties";
            duplicate_property.properties                  = std::span{duplicate_properties};
            CHECK(
                registry.registerComponent(duplicate_property).error().code ==
                schema_api::AccessErrorCode::ValidationFailed
            );
        }

    } // namespace

} // namespace delta::grfx::editor::imgui
