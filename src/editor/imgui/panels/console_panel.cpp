#include "editor/imgui/panels/console_panel.hpp"

#include "editor/editor_command_host.hpp"
#include "editor/editor_selection.hpp"
#include "scene/world.hpp"

#include <imgui.h>

#include <string>

#include "console/adapter/editor/session.hpp"

namespace delta::grfx::editor::imgui {

    ConsolePanel::ConsolePanel() {
        output_lines_.push_back("Editor console ready.");
    }

    command::CommandChangeFlags ConsolePanel::draw(
        scene::World      &world,
        EditorSelection   &selection,
        EditorCommandHost &command_host
    ) {
        command::CommandChangeFlags result_flags = command::CommandChangeFlags::None;

        ImGui::Begin("Console");
        if (ImGui::Button("Clear")) {
            output_lines_.clear();
        }
        ImGui::Separator();

        ImGui::BeginChild("ConsoleOutput", ImVec2{0.0F, -ImGui::GetFrameHeightWithSpacing()}, true);
        for (std::string const &line: output_lines_) {
            ImGui::TextUnformatted(line.c_str());
        }
        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
            ImGui::SetScrollHereY(1.0F);
        }
        ImGui::EndChild();

        bool const submitted = ImGui::InputText(
            "##ConsoleInput",
            input_buffer_.data(),
            input_buffer_.size(),
            ImGuiInputTextFlags_EnterReturnsTrue
        );
        ImGui::SameLine();
        if (ImGui::Button("Execute") || submitted) {
            result_flags |= executeInput(world, selection, command_host);
        }
        ImGui::End();

        return result_flags;
    }

    command::CommandChangeFlags ConsolePanel::executeInput(
        scene::World      &world,
        EditorSelection   &selection,
        EditorCommandHost &command_host
    ) {
        std::string const line = input_buffer_.data();
        if (line.empty()) {
            return command::CommandChangeFlags::None;
        }

        output_lines_.push_back("> " + line);
        console::EditorConsoleExecutionReport const result = session_.execute(line, world, selection, command_host);
        appendReport(result.result);

        input_buffer_.fill('\0');
        return result.flags;
    }

    void ConsolePanel::appendReport(console::CommandReport const &report) {
        if (auto const clear = report.artifacts.find("console.clear");
            clear != report.artifacts.end() && clear->second == "true") {
            output_lines_.clear();
            return;
        }

        for (std::string const &line: report.stdout_lines) {
            output_lines_.push_back(line);
        }
        for (std::string const &line: report.stderr_lines) {
            output_lines_.push_back("error: " + line);
        }
    }

} // namespace delta::grfx::editor::imgui
