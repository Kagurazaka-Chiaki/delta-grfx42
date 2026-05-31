#include "editor/imgui/widgets/property_grid.hpp"

#include <algorithm>
#include <cfloat>

namespace delta::grfx::editor::imgui {
    namespace {

        [[nodiscard]] float labelColumnWidth(PropertyGridOptions const &options) {
            return std::clamp(
                ImGui::GetFontSize() * options.label_width_em,
                options.min_label_width,
                options.max_label_width
            );
        }

        void textUnformatted(std::string_view text) {
            ImGui::TextUnformatted(text.data(), text.data() + text.size());
        }

    } // namespace

    PropertyGrid::PropertyGrid(char const *id, PropertyGridOptions options) noexcept
        : id_{id}
        , options_{options} {
    }

    bool PropertyGrid::begin() {
        constexpr ImGuiTableFlags kTableFlags =
            ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable | ImGuiTableFlags_NoSavedSettings;

        open_ = ImGui::BeginTable(id_, 2, kTableFlags);
        if (!open_) {
            return false;
        }

        ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthFixed, labelColumnWidth(options_));
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
        return true;
    }

    void PropertyGrid::end() {
        if (!open_) {
            return;
        }

        ImGui::EndTable();
        open_ = false;
    }

    bool PropertyGrid::beginRow(char const *label) {
        if (!open_) {
            return false;
        }

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("%s", label);
        ImGui::TableSetColumnIndex(1);
        ImGui::PushID(label);
        return true;
    }

    void PropertyGrid::endRow() {
        ImGui::PopID();
    }

    void PropertyGrid::prepareControl() const {
        ImGui::SetNextItemWidth(-FLT_MIN);
    }

    void PropertyGrid::textValue(char const *label, std::string_view value) {
        if (!beginRow(label)) {
            return;
        }
        textUnformatted(value);
        endRow();
    }

    void PropertyGrid::disabledValue(char const *label, std::string_view value) {
        if (!beginRow(label)) {
            return;
        }
        ImGui::TextDisabled("%.*s", static_cast<int>(value.size()), value.data());
        endRow();
    }

    void PropertyGrid::wrappedValue(char const *label, std::string_view value) {
        if (!beginRow(label)) {
            return;
        }
        ImGui::TextWrapped("%.*s", static_cast<int>(value.size()), value.data());
        endRow();
    }

    void PropertyGrid::errorValue(char const *label, std::string_view value) {
        if (!beginRow(label)) {
            return;
        }
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextWrapped("%.*s", static_cast<int>(value.size()), value.data());
        ImGui::PopStyleColor();
        endRow();
    }

    bool PropertyGrid::dragFloat(
        char const *label,
        char const *id,
        float      *value,
        float       speed,
        float       minimum,
        float       maximum,
        char const *format
    ) {
        if (!beginRow(label)) {
            return false;
        }
        prepareControl();
        bool const changed = ImGui::DragFloat(id, value, speed, minimum, maximum, format);
        endRow();
        return changed;
    }

    bool PropertyGrid::dragFloat3(char const *label, char const *id, float values[3], float speed) {
        if (!beginRow(label)) {
            return false;
        }
        prepareControl();
        bool const changed = ImGui::DragFloat3(id, values, speed);
        endRow();
        return changed;
    }

    bool PropertyGrid::sliderFloat(
        char const *label,
        char const *id,
        float      *value,
        float       minimum,
        float       maximum,
        char const *format
    ) {
        if (!beginRow(label)) {
            return false;
        }
        prepareControl();
        bool const changed = ImGui::SliderFloat(id, value, minimum, maximum, format);
        endRow();
        return changed;
    }

    bool PropertyGrid::checkbox(char const *label, char const *id, bool *value) {
        if (!beginRow(label)) {
            return false;
        }
        bool const changed = ImGui::Checkbox(id, value);
        endRow();
        return changed;
    }

    bool PropertyGrid::colorEdit4(char const *label, char const *id, float values[4], ImGuiColorEditFlags flags) {
        if (!beginRow(label)) {
            return false;
        }
        prepareControl();
        bool const changed = ImGui::ColorEdit4(id, values, flags);
        endRow();
        return changed;
    }

    bool PropertyGrid::button(char const *label, char const *id) {
        if (!beginRow(label)) {
            return false;
        }
        bool const pressed = ImGui::Button(id, ImVec2{-FLT_MIN, 0.0F});
        endRow();
        return pressed;
    }

    bool PropertyGrid::dropButton(char const *label, char const *id) {
        return button(label, id);
    }

} // namespace delta::grfx::editor::imgui
