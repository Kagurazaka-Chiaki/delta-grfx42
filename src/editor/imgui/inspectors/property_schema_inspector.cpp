#include "editor/imgui/inspectors/property_schema_inspector.hpp"

#include "editor/imgui/inspectors/property_binding_resolver.hpp"
#include "editor/imgui/inspectors/property_schema.hpp"
#include "editor/imgui/inspectors/property_schema_drawer_registry.hpp"
#include "editor/imgui/inspectors/property_schema_inspector_access.hpp"
#include "editor/imgui/inspectors/property_schema_sections.hpp"
#include "editor/imgui/widgets/property_grid.hpp"
#include "scene/schema_world_adapter.hpp"
#include "scene/world.hpp"

#include <string>

#include "schema/component.hpp"
#include "schema/property.hpp"
#include "schema/runtime/registry.hpp"
#include "schema/value.hpp"

namespace delta::grfx::editor::imgui {
    EditorComponentEditReport PropertySchemaInspector::draw(
        schema::SchemaRegistry const        &registry,
        scene::SceneComponentRegistry const &scene_registry,
        scene::World                        &world,
        scene::EntityId                      entity,
        scene::ComponentSchema const        &component_schema,
        asset::AssetServer const            &asset_server
    ) {
        EditorComponentEditReport result{};
        result.component_id   = std::string{component_schema.contract.id};
        result.component_kind = component_schema.kind;

        scene::ScenePropertyAccessContext access =
            scene::ScenePropertyAccessContext::create(world, entity, component_schema.contract.id, scene_registry);
        if (!access.valid()) {
            return result;
        }

        std::string  grid_id = std::string{component_schema.contract.label}.append("PropertyGrid");
        PropertyGrid grid{grid_id.c_str()};
        if (!grid.begin()) {
            return result;
        }

        for (schema::PropertySchema const &property: component_schema.contract.properties) {
            if (!propertyIsVisible(registry, component_schema.contract, property, access)) {
                continue;
            }

            EditorPropertyPresentation const presentation = editorPropertyPresentationFor(property);

            PropertyHandle handle = resolvePropertyHandle(registry, access, component_schema, property, presentation);
            if (!handle.valid()) {
                continue;
            }

            schema::PropertyValue value;
            if (!core::ok(handle.read(value).status)) {
                continue;
            }

            EditorPropertyDrawerKey const   drawer_key = editorPropertyDrawerKeyFor(handle);
            EditorPropertyDrawerDesc const *drawer     = editorPropertyDrawerFor(drawer_key);
            if (drawer == nullptr || drawer->draw == nullptr) {
                continue;
            }

            PropertyDrawSnapshot const snapshot{
                .handle = handle,
                .value  = value,
                .state  = handle.valueState(),
            };
            PropertyInteraction const interaction = drawer->draw(grid, snapshot);
            edit_controller_.apply(
                registry,
                access,
                handle,
                interaction,
                world,
                entity,
                result
            );
        }

        custom_sections_.draw(component_schema, access, asset_server, grid, result);
        drawSchemaActions(component_schema, grid, result);

        grid.end();

        return result;
    }

} // namespace delta::grfx::editor::imgui
