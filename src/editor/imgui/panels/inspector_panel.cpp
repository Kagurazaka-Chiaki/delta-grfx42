#include "editor/imgui/panels/inspector_panel.hpp"

#include "asset/asset_server.hpp"
#include "editor/editor_selection.hpp"
#include "editor/imgui/inspectors/component_inspector_presentation.hpp"
#include "editor/imgui/inspectors/property_schema_inspector.hpp"
#include "scene/entity.hpp"
#include "scene/query.hpp"
#include "scene/schema.hpp"
#include "scene/world.hpp"

#include <imgui.h>

#include <optional>
#include <vector>

#include "feature/builtin.hpp"

namespace delta::grfx::editor::imgui {
    namespace {

        void mergeEditorComponentReport(EditorComponentEditReport const &source, InspectorPanelReport &target) {
            if (source.schema_property_edit.has_value()) {
                target.scene_commit.schema_property_edit = source.schema_property_edit;
            }
            if (source.schema_action_request.has_value()) {
                target.scene_commit.schema_action_request = source.schema_action_request;
            }
            if (source.material_override_action != MaterialOverrideAction::None) {
                target.render_session.material_override_action = source.material_override_action;
                target.render_session.material_override_uri    = source.material_override_uri;
                target.render_session.material_override_desc   = source.material_override_desc;
            }
            if (source.component_id == "scene.transform") {
                target.viewport_intent.transform_changed = source.changed;
            } else if (source.component_id == "scene.camera") {
                target.viewport_intent.camera_changed = source.changed;
            } else if (source.component_id == "scene.static_mesh") {
                target.viewport_intent.frame_static_mesh_after_commit = source.frame_static_mesh_after_commit;
            }
        }

    } // namespace

    InspectorPanel::InspectorPanel() {
        scene::registerComponentSchemas(schema_registry_, feature::builtinFeatureCatalog().sceneComponentRegistry());
    }

    InspectorPanelReport InspectorPanel::draw(
        EditorSelection const    &selection,
        scene::World             &world,
        asset::AssetServer const &asset_server
    ) {
        ImGui::Begin("Inspector", nullptr, ImGuiWindowFlags_HorizontalScrollbar);

        InspectorPanelReport result{};
        result.schema_registry = &schema_registry_;
        if (!selection.hasSelection() || !world.isAlive(selection.entity)) {
            ImGui::TextDisabled("No selection");
        } else {
            auto const                          &catalog        = feature::builtinFeatureCatalog();
            auto const                          &scene_registry = catalog.sceneComponentRegistry();
            scene::EntityId const                entity         = selection.entity;
            std::vector<scene::ComponentSummary> components =
                scene::queryComponents(world, entity, scene_registry);
            sortEditorComponentSummaries(components, scene_registry);
            for (scene::ComponentSummary const &component: components) {
                EditorComponentPresentationDesc const *presentation = editorComponentPresentation(component.kind);
                ImGuiTreeNodeFlags const               flags =
                    presentation == nullptr || presentation->default_open ? ImGuiTreeNodeFlags_DefaultOpen : 0;
                if (!ImGui::CollapsingHeader(component.display_name.data(), flags)) {
                    continue;
                }

                if (std::optional<scene::ComponentSchema> const component_schema =
                        scene::componentSchema(scene_registry, component.schema_id);
                    component_schema.has_value()) {
                    mergeEditorComponentReport(
                        property_schema_inspector_.draw(
                            schema_registry_,
                            scene_registry,
                            world,
                            entity,
                            *component_schema,
                            asset_server
                        ),
                        result
                    );
                }
            }
        }

        ImGui::End();
        return result;
    }

} // namespace delta::grfx::editor::imgui
