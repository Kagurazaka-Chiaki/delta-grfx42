#include "editor/imgui/widgets/viewport_header.hpp"

#include "editor/viewport/viewport_options.hpp"

#include <imgui.h>

#include <cstdio>

namespace delta::grfx::editor::imgui {
    namespace {

        float comboTotalWidth(char const *visible_label, float item_width) {
            if (visible_label == nullptr || visible_label[0] == '\0') {
                return item_width;
            }

            return item_width + ImGui::GetStyle().ItemInnerSpacing.x + ImGui::CalcTextSize(visible_label).x;
        }

        float aspectComboWidth(bool compact) {
            return ImGui::GetFontSize() * (compact ? 4.8F : 6.5F);
        }

        float resolutionComboWidth(bool compact) {
            return ImGui::GetFontSize() * (compact ? 6.2F : 8.0F);
        }

        float rigComboWidth(bool compact) {
            return ImGui::GetFontSize() * (compact ? 6.4F : 8.2F);
        }

        float viewportOptionGroupWidth(bool compact, bool show_aspect, bool show_res, bool show_rig) {
            float width = 0.0F;
            if (show_rig) {
                width += comboTotalWidth(compact ? "" : "Rig", rigComboWidth(compact));
            }

            if (show_rig && (show_aspect || show_res)) {
                width += ImGui::GetStyle().ItemSpacing.x * 2.0F + ImGui::CalcTextSize("|").x;
            }

            if (show_aspect) {
                width += comboTotalWidth(compact ? "" : "Aspect", aspectComboWidth(compact));
            }

            if (show_aspect && show_res) {
                width += ImGui::GetStyle().ItemSpacing.x * 2.0F + ImGui::CalcTextSize("|").x;
            }

            if (show_res) {
                width += comboTotalWidth(compact ? "" : "Resolution", resolutionComboWidth(compact));
            }

            return width;
        }

        void drawRigCombo(viewport::ViewportCameraRigMode &rig_mode, bool compact) {
            ImGui::SetNextItemWidth(rigComboWidth(compact));
            char const *label = compact ? "##ViewportCameraRig" : "Rig##ViewportCameraRig";
            if (ImGui::BeginCombo(label, viewport::viewportCameraRigModeName(rig_mode))) {
                constexpr viewport::ViewportCameraRigMode kModes[]{
                    viewport::ViewportCameraRigMode::Orbit,
                    viewport::ViewportCameraRigMode::FreeLook,
                };
                for (viewport::ViewportCameraRigMode mode: kModes) {
                    bool const is_selected = rig_mode == mode;
                    if (ImGui::Selectable(viewport::viewportCameraRigModeName(mode), is_selected)) {
                        rig_mode = mode;
                    }
                    if (is_selected) {
                        ImGui::SetItemDefaultFocus();
                    }
                }
                ImGui::EndCombo();
            }
        }

        void drawAspectCombo(viewport::ViewportAspectMode &aspect_mode, bool compact) {
            ImGui::SetNextItemWidth(aspectComboWidth(compact));
            char const *label = compact ? "##ViewportAspect" : "Aspect##ViewportAspect";
            if (ImGui::BeginCombo(label, viewport::viewportAspectModeName(aspect_mode))) {
                constexpr viewport::ViewportAspectMode kModes[]{
                    viewport::ViewportAspectMode::Free,
                    viewport::ViewportAspectMode::Ratio16x9,
                    viewport::ViewportAspectMode::Ratio16x10,
                    viewport::ViewportAspectMode::Ratio4x3,
                    viewport::ViewportAspectMode::Square,
                };
                for (viewport::ViewportAspectMode mode: kModes) {
                    bool const is_selected = aspect_mode == mode;
                    if (ImGui::Selectable(viewport::viewportAspectModeName(mode), is_selected)) {
                        aspect_mode = mode;
                    }
                    if (is_selected) {
                        ImGui::SetItemDefaultFocus();
                    }
                }
                ImGui::EndCombo();
            }
        }

        void drawResolutionCombo(viewport::ViewportResolutionMode &resolution_mode, bool compact) {
            ImGui::SetNextItemWidth(resolutionComboWidth(compact));
            char const *label = compact ? "##ViewportResolution" : "Resolution##ViewportResolution";
            if (ImGui::BeginCombo(label, viewport::viewportResolutionModeName(resolution_mode))) {
                constexpr viewport::ViewportResolutionMode kModes[]{
                    viewport::ViewportResolutionMode::Free,
                    viewport::ViewportResolutionMode::Resolution1280x720,
                    viewport::ViewportResolutionMode::Resolution1920x1080,
                    viewport::ViewportResolutionMode::Resolution2560x1440,
                    viewport::ViewportResolutionMode::Resolution3840x2160,
                };
                for (viewport::ViewportResolutionMode mode: kModes) {
                    bool const is_selected = resolution_mode == mode;
                    if (ImGui::Selectable(viewport::viewportResolutionModeName(mode), is_selected)) {
                        resolution_mode = mode;
                    }
                    if (is_selected) {
                        ImGui::SetItemDefaultFocus();
                    }
                }
                ImGui::EndCombo();
            }
        }

    } // namespace

    ViewportHeaderResult ViewportHeader::draw(ViewportHeaderDesc desc) {
        ViewportHeaderResult result{};
        float const          content_min_x = ImGui::GetCursorPosX();
        float const          width         = ImGui::GetContentRegionAvail().x;
        bool const           compact       = width < 520.0F;
        bool const           show_size     = width >= 430.0F;
        bool const           show_aspect   = desc.aspect_mode != nullptr;
        bool const           show_res      = desc.resolution_mode != nullptr;
        bool const           show_rig      = desc.camera_rig_mode != nullptr;

        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2{6.0F, 3.0F});

        if (desc.reset_camera_enabled) {
            if (ImGui::Button("Reset")) {
                result.reset_camera_requested = true;
            }
        }

        float const group_width = viewportOptionGroupWidth(compact, show_aspect, show_res, show_rig);
        float const current_x =
            desc.reset_camera_enabled ? ImGui::GetCursorPosX() : content_min_x;
        float const center_x      = content_min_x + (width - group_width) * 0.5F;
        bool        group_on_line = false;
        if (group_width > 0.0F && center_x > current_x + ImGui::GetStyle().ItemSpacing.x) {
            if (desc.reset_camera_enabled) {
                ImGui::SameLine();
            }
            ImGui::SetCursorPosX(center_x);
            group_on_line = true;
        }

        if (show_rig) {
            if (!group_on_line && desc.reset_camera_enabled) {
                ImGui::SameLine();
            }
            drawRigCombo(*desc.camera_rig_mode, compact);
            group_on_line = true;
        }

        if (show_aspect) {
            if (show_rig) {
                ImGui::SameLine();
                ImGui::TextDisabled("|");
                ImGui::SameLine();
            } else if (!group_on_line && desc.reset_camera_enabled) {
                ImGui::SameLine();
            }
            drawAspectCombo(*desc.aspect_mode, compact);
            group_on_line = true;
        }

        if (show_res) {
            ImGui::SameLine();
            ImGui::TextDisabled("|");
            ImGui::SameLine();
            drawResolutionCombo(*desc.resolution_mode, compact);
        }

        if (show_size) {
            char size_text[32]{};
            std::snprintf(size_text, sizeof(size_text), "%dx%d", desc.render_target_width, desc.render_target_height);

            float const text_width = ImGui::CalcTextSize(size_text).x;
            float const right_x    = ImGui::GetWindowContentRegionMax().x - text_width;
            if (ImGui::GetCursorPosX() + ImGui::GetStyle().ItemSpacing.x < right_x) {
                ImGui::SameLine();
                ImGui::SetCursorPosX(right_x);
                ImGui::TextDisabled("%s", size_text);
            }
        }

        ImGui::PopStyleVar();
        ImGui::Separator();
        return result;
    }

} // namespace delta::grfx::editor::imgui
