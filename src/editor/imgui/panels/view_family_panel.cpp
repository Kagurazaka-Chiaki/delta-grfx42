#include "editor/imgui/panels/view_family_panel.hpp"

#include "render/view/view_family.hpp"

#include <imgui.h>

namespace delta::grfx::editor::imgui {

    void ViewFamilyPanel::draw(render::ViewFamily const &view_family) {
        ImGui::Begin("View Family");

        ImGui::Text("Views: %zu", view_family.size());
        ImGui::Separator();

        if (ImGui::BeginTable("ViewFamilyViews", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
            ImGui::TableSetupColumn("Name");
            ImGui::TableSetupColumn("X");
            ImGui::TableSetupColumn("Y");
            ImGui::TableSetupColumn("Width");
            ImGui::TableSetupColumn("Height");
            ImGui::TableHeadersRow();

            for (render::ViewFamilyEntry const &entry: view_family.views()) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(entry.debug_name.c_str());
                ImGui::TableNextColumn();
                ImGui::Text("%d", entry.viewport.x);
                ImGui::TableNextColumn();
                ImGui::Text("%d", entry.viewport.y);
                ImGui::TableNextColumn();
                ImGui::Text("%d", entry.viewport.width);
                ImGui::TableNextColumn();
                ImGui::Text("%d", entry.viewport.height);
            }

            ImGui::EndTable();
        }

        ImGui::End();
    }

} // namespace delta::grfx::editor::imgui
