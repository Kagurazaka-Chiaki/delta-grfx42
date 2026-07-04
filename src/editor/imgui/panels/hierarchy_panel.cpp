#include "editor/imgui/panels/hierarchy_panel.hpp"

#include "editor/editor_selection.hpp"
#include "scene/entity.hpp"
#include "scene/hierarchy.hpp"
#include "scene/world.hpp"

#include <imgui.h>

#include <optional>

namespace delta::grfx::editor::imgui {
    namespace {

        inline constexpr char kSceneEntityPayloadType[] = "DELTA_GRFX_SCENE_ENTITY";

        struct HierarchyDragDropOutcome {
            std::optional<HierarchyReparentIntent> reparent;
        };

        [[nodiscard]] HierarchyDragDropOutcome acceptEntityDrop(
            std::optional<scene::EntityId> parent
        ) {
            HierarchyDragDropOutcome result{};
            if (!ImGui::BeginDragDropTarget()) {
                return result;
            }

            ImGuiPayload const *payload = ImGui::AcceptDragDropPayload(kSceneEntityPayloadType);
            if (payload != nullptr && payload->DataSize == sizeof(scene::EntityId)) {
                scene::EntityId const dragged = *static_cast<scene::EntityId const *>(payload->Data);
                result.reparent               = HierarchyReparentIntent{.entity = dragged, .parent = parent};
            }

            ImGui::EndDragDropTarget();
            return result;
        }

        void drawEntityDragSource(scene::SceneTreeNodeView const &node) {
            if (!ImGui::BeginDragDropSource()) {
                return;
            }

            scene::EntityId const entity = node.summary.entity;
            ImGui::SetDragDropPayload(kSceneEntityPayloadType, &entity, sizeof(entity));
            ImGui::TextUnformatted(node.summary.display_name.c_str());
            ImGui::EndDragDropSource();
        }

        [[nodiscard]] HierarchyDragDropOutcome drawEntityNode(
            scene::SceneTreeSnapshot const &tree,
            scene::EntityId                 entity,
            EditorSelection                &selection
        ) {
            auto const node_iter = tree.nodes.find(entity);
            if (node_iter == tree.nodes.end()) {
                return {};
            }

            scene::SceneTreeNodeView const &node         = node_iter->second;
            bool const                      is_selected  = selection.entity == entity;
            bool const                      has_children = !node.children.empty();
            ImGuiTreeNodeFlags              flags =
                ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
            if (is_selected) {
                flags |= ImGuiTreeNodeFlags_Selected;
            }
            if (!has_children) {
                flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
            }

            ImGui::PushID(static_cast<int>(entity.index));
            bool const open = ImGui::TreeNodeEx(node.summary.display_name.c_str(), flags);
            if (ImGui::IsItemClicked()) {
                selection.entity = entity;
            }

            drawEntityDragSource(node);
            HierarchyDragDropOutcome result = acceptEntityDrop(entity);

            if (has_children && open) {
                for (scene::EntityId const child: node.children) {
                    HierarchyDragDropOutcome const child_result = drawEntityNode(tree, child, selection);
                    if (!result.reparent.has_value() && child_result.reparent.has_value()) {
                        result.reparent = child_result.reparent;
                    }
                }
                ImGui::TreePop();
            }
            ImGui::PopID();
            return result;
        }

    } // namespace

    HierarchyPanelReport HierarchyPanel::draw(scene::World &world, EditorSelection &selection) {
        HierarchyPanelReport report{};
        ImGui::Begin("Hierarchy");
        ImGui::TextDisabled("Scene");
        if (show_reparent_error_) {
            ImGui::TextDisabled("Cannot reparent entity.");
        }
        ImGui::Separator();

        ImGuiTreeNodeFlags const scene_flags =
            ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
        if (ImGui::TreeNodeEx("Scene", scene_flags)) {
            HierarchyDragDropOutcome const root_drop = acceptEntityDrop(std::nullopt);
            if (root_drop.reparent.has_value()) {
                report.reparent = root_drop.reparent;
            }

            scene::SceneTreeSnapshot const tree = scene::buildSceneTreeSnapshot(world);
            for (scene::EntityId const root: tree.roots) {
                HierarchyDragDropOutcome const node_result = drawEntityNode(tree, root, selection);
                if (!report.reparent.has_value() && node_result.reparent.has_value()) {
                    report.reparent = node_result.reparent;
                }
            }

            ImGui::TreePop();
        }

        ImGui::End();
        return report;
    }

    void HierarchyPanel::setReparentCommandSucceeded(bool succeeded) noexcept {
        show_reparent_error_ = !succeeded;
    }

} // namespace delta::grfx::editor::imgui
