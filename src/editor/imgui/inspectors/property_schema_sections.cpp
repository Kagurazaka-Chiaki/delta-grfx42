#include "editor/imgui/inspectors/property_schema_sections.hpp"

#include "asset/mesh/static_mesh_asset.hpp"
#include "editor/imgui/inspectors/material_inspector.hpp"
#include "editor/imgui/widgets/property_grid.hpp"
#include "scene/schema_world_adapter.hpp"

#include <array>
#include <string>

#include "feature/static_mesh/component.hpp"
#include "schema/action.hpp"
#include "schema/component.hpp"

namespace delta::grfx::editor::imgui {
    namespace {

        [[nodiscard]] char const *builtinStaticMeshName(asset::mesh::BuiltinStaticMeshAssetKind kind) noexcept {
            switch (kind) {
                case asset::mesh::BuiltinStaticMeshAssetKind::Cube:
                    return "Cube";
            }
            return "Unknown";
        }

        [[nodiscard]] char const *staticMeshRefKindName(asset::mesh::StaticMeshAssetRefKind kind) noexcept {
            switch (kind) {
                case asset::mesh::StaticMeshAssetRefKind::Builtin:
                    return "Builtin";
                case asset::mesh::StaticMeshAssetRefKind::Asset:
                    return "Asset";
            }
            return "Unknown";
        }

        void drawStaticMeshDetails(scene::StaticMeshComponent const &component, PropertyGrid &grid) {
            grid.textValue("Ref Kind", staticMeshRefKindName(component.mesh.kind));
            if (component.mesh.kind == asset::mesh::StaticMeshAssetRefKind::Builtin) {
                grid.textValue("Builtin", builtinStaticMeshName(component.mesh.builtin));
            } else {
                grid.wrappedValue("URI", component.mesh.canonical_uri);
            }
            grid.textValue("Asset Id", std::to_string(static_cast<unsigned long long>(component.mesh.asset_id.value)));
        }

        void drawStaticMeshMaterialOverrideSection(
            scene::StaticMeshComponent const &component,
            asset::AssetServer const         &asset_server,
            MaterialInspector                &material_inspector,
            EditorComponentEditResult        &result
        ) {
            MaterialInspectorResult const material_result = material_inspector.draw(component.material, asset_server);
            result.material_override_action               = material_result.action;
            result.material_override_uri                  = material_result.material_uri;
            result.material_override_desc                 = material_result.material_desc;
        }

        void drawStaticMeshInspectorSection(EditorCustomInspectorSectionContext &context) {
            scene::StaticMeshComponent const *static_mesh =
                context.access.component<scene::StaticMeshComponent>();
            if (static_mesh == nullptr) {
                return;
            }

            drawStaticMeshDetails(*static_mesh, context.grid);
            drawStaticMeshMaterialOverrideSection(
                *static_mesh,
                context.asset_server,
                context.material_inspector,
                context.result
            );
        }

        constexpr std::array<EditorCustomInspectorSectionDesc, 1> kCustomInspectorSections{
            EditorCustomInspectorSectionDesc{
                                             .id           = "editor.static_mesh.material_override",
                                             .component_id = "scene.static_mesh",
                                             .draw         = drawStaticMeshInspectorSection,
                                             },
        };

    } // namespace

    std::span<EditorCustomInspectorSectionDesc const> editorCustomInspectorSections() noexcept {
        return kCustomInspectorSections;
    }

    void CustomInspectorSections::draw(
        scene::ComponentSchema const            &component_schema,
        scene::ScenePropertyAccessContext const &access,
        asset::AssetServer const                &asset_server,
        PropertyGrid                            &grid,
        EditorComponentEditResult               &result
    ) {
        EditorCustomInspectorSectionContext context{
            .component_schema   = component_schema,
            .access             = access,
            .asset_server       = asset_server,
            .grid               = grid,
            .result             = result,
            .material_inspector = material_inspector_,
        };
        for (EditorCustomInspectorSectionDesc const &section: editorCustomInspectorSections()) {
            if (section.component_id == component_schema.contract.id && section.draw != nullptr) {
                section.draw(context);
            }
        }
    }

    void drawSchemaActions(
        scene::ComponentSchema const &component_schema,
        PropertyGrid                 &grid,
        EditorComponentEditResult    &result
    ) {
        for (schema::ActionSchema const &action: component_schema.contract.actions) {
            if (!action.command_id.empty() && grid.button(action.ui.label.data(), action.id.data())) {
                result.schema_action_request = SchemaActionRequest{
                    .component_id = std::string{component_schema.contract.id},
                    .action_id    = std::string{action.id},
                    .command_id   = std::string{action.command_id},
                };
            }
        }
    }

} // namespace delta::grfx::editor::imgui
