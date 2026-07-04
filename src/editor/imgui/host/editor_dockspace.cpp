#include "editor/imgui/host/editor_dockspace.hpp"

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>

namespace delta::grfx::editor::imgui {
    namespace {

        constexpr float kHierarchyWidthRatio = 0.18F;
        constexpr float kInspectorWidthRatio = 0.24F;
        constexpr float kBottomHeightRatio   = 0.26F;

        constexpr float kMinHierarchyWidth = 220.0F;
        constexpr float kMaxHierarchyWidth = 360.0F;
        constexpr float kMinInspectorWidth = 280.0F;
        constexpr float kMaxInspectorWidth = 460.0F;
        constexpr float kMinBottomHeight   = 180.0F;
        constexpr float kMaxBottomHeight   = 340.0F;
        constexpr float kMinSplitRatio     = 0.001F;
        constexpr float kMaxSplitRatio     = 0.999F;

        [[nodiscard]] float positive(float value) {
            return std::max(value, 1.0F);
        }

        [[nodiscard]] float splitRatio(float size, float available_size) {
            return std::clamp(size / positive(available_size), kMinSplitRatio, kMaxSplitRatio);
        }

        void buildDefaultDockLayout(ImGuiID dockspace_id, ImVec2 dockspace_size) {
            float const width  = positive(dockspace_size.x);
            float const height = positive(dockspace_size.y);

            float const hierarchy_width =
                std::clamp(width * kHierarchyWidthRatio, kMinHierarchyWidth, kMaxHierarchyWidth);
            float const remaining_after_hierarchy = positive(width - hierarchy_width);
            float const inspector_width =
                std::clamp(width * kInspectorWidthRatio, kMinInspectorWidth, kMaxInspectorWidth);
            float const bottom_height = std::clamp(height * kBottomHeightRatio, kMinBottomHeight, kMaxBottomHeight);

            ImGui::DockBuilderRemoveNode(dockspace_id);
            ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
            ImGui::DockBuilderSetNodeSize(dockspace_id, ImVec2{width, height});

            ImGuiID main_id   = dockspace_id;
            ImGuiID left_id   = 0;
            ImGuiID right_id  = 0;
            ImGuiID bottom_id = 0;

            ImGui::DockBuilderSplitNode(main_id, ImGuiDir_Left, splitRatio(hierarchy_width, width), &left_id, &main_id);
            ImGui::DockBuilderSplitNode(
                main_id,
                ImGuiDir_Right,
                splitRatio(inspector_width, remaining_after_hierarchy),
                &right_id,
                &main_id
            );
            ImGui::DockBuilderSplitNode(main_id, ImGuiDir_Down, splitRatio(bottom_height, height), &bottom_id, &main_id);

            ImGui::DockBuilderDockWindow("Hierarchy", left_id);
            ImGui::DockBuilderDockWindow("Inspector", right_id);
            ImGui::DockBuilderDockWindow("Debug", right_id);
            ImGui::DockBuilderDockWindow("Scene View", main_id);
            ImGui::DockBuilderDockWindow("Preview", main_id);
            ImGui::DockBuilderDockWindow("Content", bottom_id);
            ImGui::DockBuilderDockWindow("Console", bottom_id);
            ImGui::DockBuilderFinish(dockspace_id);
        }

    } // namespace

    void EditorDockspace::requestResetLayout() {
        reset_layout_requested_ = true;
    }

    void EditorDockspace::draw(EditorDockspaceDesc const &desc) {
        ImGuiViewport const *viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(
            ImVec2{
                viewport->WorkSize.x,
                std::max(1.0F, viewport->WorkSize.y - desc.reserved_bottom_height),
            }
        );
        ImGui::SetNextWindowViewport(viewport->ID);

        ImGuiWindowFlags const window_flags =
            ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0F);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0F);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{0.0F, 0.0F});

        bool is_open = true;
        ImGui::Begin(desc.window_name, &is_open, window_flags);
        ImGui::PopStyleVar(3);

        if (desc.draw_menu_bar != nullptr) {
            desc.draw_menu_bar(desc.user_data);
        }

        ImGuiID const dockspace_id   = ImGui::GetID(desc.dockspace_id_name);
        ImVec2 const  dockspace_size = ImGui::GetContentRegionAvail();
        if (reset_layout_requested_ || ImGui::DockBuilderGetNode(dockspace_id) == nullptr) {
            buildDefaultDockLayout(dockspace_id, dockspace_size);
            reset_layout_requested_ = false;
        }

        ImGui::DockSpace(dockspace_id, ImVec2{0.0F, 0.0F}, ImGuiDockNodeFlags_None);

        ImGui::End();
    }

} // namespace delta::grfx::editor::imgui
