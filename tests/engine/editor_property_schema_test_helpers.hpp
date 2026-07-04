#ifndef DELTA_GRFX_TESTS_ENGINE_EDITOR_PROPERTY_SCHEMA_TEST_HELPERS_HPP
#define DELTA_GRFX_TESTS_ENGINE_EDITOR_PROPERTY_SCHEMA_TEST_HELPERS_HPP

#include "core/reflection.hpp"
#include "scene/schema.hpp"
#include "scene/schema_world_adapter.hpp"

#include <string_view>

#include "feature/builtin.hpp"
#include "schema/runtime/property_access.hpp"
#include "schema/runtime/registry.hpp"
#include "schema/value.hpp"

namespace delta::grfx::editor::imgui::test {

    namespace schema_api = delta::grfx::schema;

    [[nodiscard]] inline scene::SceneComponentRegistry const &sceneComponentRegistry() noexcept {
        return feature::builtinFeatureCatalog().sceneComponentRegistry();
    }

    [[nodiscard]] inline schema_api::SchemaRegistry sceneRegistry() {
        schema_api::SchemaRegistry registry;
        scene::registerComponentSchemas(registry, sceneComponentRegistry());
        return registry;
    }

    [[nodiscard]] inline bool hasProperty(scene::ComponentSchema const &schema, std::string_view id) noexcept {
        for (schema_api::PropertySchema const &property: schema.contract.properties) {
            if (property.id == id) {
                return true;
            }
        }
        return false;
    }

    [[nodiscard]] inline schema_api::PropertySchema const *findProperty(
        scene::ComponentSchema const &schema,
        std::string_view              id
    ) noexcept {
        for (schema_api::PropertySchema const &property: schema.contract.properties) {
            if (property.id == id) {
                return &property;
            }
        }
        return nullptr;
    }

    [[nodiscard]] inline schema_api::ActionSchema const *findAction(
        scene::ComponentSchema const &schema,
        std::string_view              id
    ) noexcept {
        for (schema_api::ActionSchema const &action: schema.contract.actions) {
            if (action.id == id) {
                return &action;
            }
        }
        return nullptr;
    }

    [[nodiscard]] inline bool hasAnySceneProperty(std::string_view id) noexcept {
        for (scene::ComponentSchema const &schema: scene::componentSchemas(sceneComponentRegistry())) {
            if (hasProperty(schema, id)) {
                return true;
            }
        }
        return false;
    }

    template<typename ComponentT>
    [[nodiscard]] schema_api::SchemaOperationOutcome readProperty(
        scene::ComponentSchema const     &component_schema,
        schema_api::PropertySchema const &property,
        ComponentT const                 &component,
        schema_api::PropertyValue        &out_value
    ) {
        schema_api::PropertyAccessContext const context{
            .read_object  = {&component},
            .write_object = {},
        };
        return schema_api::readProperty(
            component_schema.contract.type_info,
            property,
            context,
            out_value
        );
    }

    template<typename ComponentT>
    [[nodiscard]] schema_api::SchemaOperationOutcome writeProperty(
        scene::ComponentSchema const     &component_schema,
        schema_api::PropertySchema const &property,
        ComponentT                       &component,
        schema_api::PropertyValue const  &value
    ) {
        schema_api::PropertyAccessContext context{
            .read_object  = {&component},
            .write_object = {&component},
        };
        return schema_api::writeProperty(
            component_schema.contract.type_info,
            property,
            context,
            value
        );
    }

} // namespace delta::grfx::editor::imgui::test

#endif // DELTA_GRFX_TESTS_ENGINE_EDITOR_PROPERTY_SCHEMA_TEST_HELPERS_HPP
