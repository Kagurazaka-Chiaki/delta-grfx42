#include "editor/imgui/hierarchy_panel.hpp"

#include "command/core/command.hpp"
#include "command/scene/reparent.hpp"
#include "editor/editor_command_host.hpp"
#include "editor/editor_selection.hpp"
#include "scene/entity.hpp"
#include "scene/hierarchy.hpp"
#include "scene/world.hpp"

#include <imgui.h>

#include <memory>
#include <optional>

namespace delta::grfx::editor::imgui {
    namespace {

        inline constexpr char kSceneEntityPayloadType[] = "DELTA_GRFX_SCENE_ENTITY";

        struct HierarchyDragDropResult {
            command::CommandChangeFlags flags          = command::CommandChangeFlags::None;
            bool                        attempted_drop = false;
        };

        [[nodiscard]] command::CommandChangeFlags executeReparent(
            scene::World                  &world,
            EditorSelection               &selection,
            EditorCommandHost             &command_host,
            scene::EntityId                entity,
            std::optional<scene::EntityId> parent
        ) {
            command::CommandChangeFlags const flags = command_host.executeCommand(
                world,
                selection,
                std::make_unique<command::ReparentEntityCommand>(entity, parent, scene::ReparentMode::KeepWorld)
            );
            if (command::hasAny(flags)) {
                selection.entity = entity;
            }
            return flags;
        }

        [[nodiscard]] HierarchyDragDropResult acceptEntityDrop(
            scene::World                  &world,
            EditorSelection               &selection,
            EditorCommandHost             &command_host,
            std::optional<scene::EntityId> parent
        ) {
            HierarchyDragDropResult result{};
            if (!ImGui::BeginDragDropTarget()) {
                return result;
            }

            ImGuiPayload const *payload = ImGui::AcceptDragDropPayload(kSceneEntityPayloadType);
            if (payload != nullptr && payload->DataSize == sizeof(scene::EntityId)) {
                scene::EntityId const dragged = *static_cast<scene::EntityId const *>(payload->Data);
                result.attempted_drop         = true;
                result.flags                  = executeReparent(world, selection, command_host, dragged, parent);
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

        [[nodiscard]] HierarchyDragDropResult drawEntityNode(
            scene::World                   &world,
            scene::SceneTreeSnapshot const &tree,
            scene::EntityId                 entity,
            EditorSelection                &selection,
            EditorCommandHost              &command_host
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
            HierarchyDragDropResult result = acceptEntityDrop(world, selection, command_host, entity);

            if (has_children && open) {
                for (scene::EntityId const child: node.children) {
                    HierarchyDragDropResult const child_result =
                        drawEntityNode(world, tree, child, selection, command_host);
                    result.flags |= child_result.flags;
                    result.attempted_drop = result.attempted_drop || child_result.attempted_drop;
                }
                ImGui::TreePop();
            }
            ImGui::PopID();
            return result;
        }

    } // namespace

    command::CommandChangeFlags HierarchyPanel::draw(
        scene::World      &world,
        EditorSelection   &selection,
        EditorCommandHost &command_host
    ) {
        command::CommandChangeFlags result_flags = command::CommandChangeFlags::None;
        ImGui::Begin("Hierarchy");
        ImGui::TextDisabled("Scene");
        if (show_reparent_error_) {
            ImGui::TextDisabled("Cannot reparent entity.");
        }
        ImGui::Separator();

        ImGuiTreeNodeFlags const scene_flags =
            ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
        if (ImGui::TreeNodeEx("Scene", scene_flags)) {
            HierarchyDragDropResult const root_drop =
                acceptEntityDrop(world, selection, command_host, std::nullopt);
            result_flags |= root_drop.flags;
            if (root_drop.attempted_drop) {
                show_reparent_error_ = !command::hasAny(root_drop.flags);
            }

            scene::SceneTreeSnapshot const tree = scene::buildSceneTreeSnapshot(world);
            for (scene::EntityId const root: tree.roots) {
                HierarchyDragDropResult const node_result =
                    drawEntityNode(world, tree, root, selection, command_host);
                result_flags |= node_result.flags;
                if (node_result.attempted_drop) {
                    show_reparent_error_ = !command::hasAny(node_result.flags);
                }
            }

            ImGui::TreePop();
        }

        ImGui::End();
        if (command::hasAny(result_flags)) {
            show_reparent_error_ = false;
        }
        return result_flags;
    }

} // namespace delta::grfx::editor::imgui
