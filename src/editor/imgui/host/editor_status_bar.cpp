#include "editor/imgui/host/editor_status_bar.hpp"

#include "editor/editor_frame_stats.hpp"

#include <imgui.h>

#include <algorithm>

namespace delta::grfx::editor::imgui {
    namespace {

        [[nodiscard]] float milliseconds(float seconds) {
            return seconds * 1000.0F;
        }

    } // namespace

    float EditorStatusBar::height() {
        ImGuiStyle const &style = ImGui::GetStyle();
        return ImGui::GetTextLineHeight() + style.WindowPadding.y * 2.0F + style.WindowBorderSize * 2.0F;
    }

    void EditorStatusBar::draw(EditorFrameStats const &stats, int viewport_width, int viewport_height) {
        float const          status_bar_height = height();
        ImGuiViewport const *viewport          = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(ImVec2{viewport->WorkPos.x, viewport->WorkPos.y + viewport->WorkSize.y - status_bar_height});
        ImGui::SetNextWindowSize(ImVec2{viewport->WorkSize.x, status_bar_height});
        ImGui::SetNextWindowViewport(viewport->ID);

        ImGuiWindowFlags const window_flags =
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
            ImGuiWindowFlags_NoNavFocus;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0F);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0F);

        bool is_open = true;
        ImGui::Begin("EditorStatusBar", &is_open, window_flags);
        ImGui::PopStyleVar(2);

        ImGui::AlignTextToFramePadding();
        ImGui::Text(
            "FPS %.0f | Frame %.2f ms | Dt %.2f ms | Raw %.2f ms | Elapsed %.1f s | Viewport %dx%d",
            stats.smoothed_fps,
            milliseconds(stats.smoothed_frame_seconds),
            milliseconds(stats.delta_seconds),
            milliseconds(stats.raw_delta_seconds),
            stats.elapsed_seconds,
            viewport_width,
            viewport_height
        );

        ImGui::SameLine();
        ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), ImGui::GetWindowWidth() - 110.0F));
        ImGui::TextUnformatted("Ready");

        ImGui::End();
    }

} // namespace delta::grfx::editor::imgui
