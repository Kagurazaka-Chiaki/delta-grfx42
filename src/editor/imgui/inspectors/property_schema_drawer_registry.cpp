#include "editor/imgui/inspectors/property_schema_drawer_registry.hpp"

#include "editor/imgui/drag_drop/asset_drag_payload.hpp"
#include "editor/imgui/inspectors/property_handle.hpp"
#include "editor/imgui/widgets/property_grid.hpp"
#include "math/scalar.hpp"

#include <imgui.h>

#include <array>
#include <cfloat>
#include <cstddef>
#include <cstdio>
#include <string>
#include <utility>
#include <variant>

#include "schema/property.hpp"

namespace delta::grfx::editor::imgui {
    namespace {

        [[nodiscard]] PropertyInteraction handled(schema::PropertyValue value) {
            PropertyInteraction result{};
            result.handled      = true;
            result.edited_value = std::move(value);
            return result;
        }

        [[nodiscard]] std::string assetRefFieldText(
            schema::AssetRefValue const      &asset_ref,
            EditorPropertyPresentation const &presentation
        ) {
            if (!asset_ref.uri.empty()) {
                return asset_ref.uri;
            }
            if (asset_ref.id != 0U) {
                return std::string{"<asset id: "} + std::to_string(asset_ref.id) + ">";
            }
            if (presentation.asset_ref.has_value()) {
                return std::string{presentation.asset_ref->empty_text};
            }
            return "<builtin default>";
        }

        [[nodiscard]] bool acceptsAssetPayload(
            EditorPropertyPresentation const &presentation,
            ImGuiPayload const               *payload
        ) {
            return presentation.asset_ref.has_value() && payload != nullptr &&
                   presentation.asset_ref->accepted_payload_type == payload->DataType &&
                   payload->DataSize == sizeof(AssetDragPayload);
        }

        [[nodiscard]] bool payloadHasUri(AssetDragPayload const &payload) noexcept {
            return payload.canonical_uri[0] != '\0';
        }

        [[nodiscard]] PropertyInteraction drawBool(PropertyGrid &grid, PropertyDrawSnapshot const &snapshot) {
            schema::PropertySchema const &property   = snapshot.handle.property();
            auto const                   *bool_value = std::get_if<bool>(&snapshot.value);
            if (bool_value == nullptr) {
                return {};
            }

            bool                edited_value = *bool_value;
            PropertyInteraction result       = handled(edited_value);
            result.changed                   = grid.checkbox(property.ui.label.data(), imguiId(property).c_str(), &edited_value);
            result.edited_value              = edited_value;
            return result;
        }

        [[nodiscard]] PropertyInteraction drawFloat(PropertyGrid &grid, PropertyDrawSnapshot const &snapshot) {
            schema::PropertySchema const     &property     = snapshot.handle.property();
            EditorPropertyPresentation const &presentation = snapshot.handle.presentation();
            auto const                       *float_value  = std::get_if<core::f32>(&snapshot.value);
            if (float_value == nullptr) {
                return {};
            }

            float       edited_value  = *float_value;
            float       display_value = edited_value;
            char const *format        = "%.3f";
            if (presentation.float_display_mode == EditorFloatDisplayMode::RadiansAsDegrees) {
                display_value = math::degrees(display_value);
                format        = "%.1f deg";
            }

            PropertyInteraction result = handled(edited_value);
            result.changed             = grid.dragFloat(
                property.ui.label.data(),
                imguiId(property).c_str(),
                &display_value,
                presentation.drag_speed,
                presentation.minimum,
                presentation.maximum,
                format
            );
            result.activated              = ImGui::IsItemActivated();
            result.deactivated_after_edit = ImGui::IsItemDeactivatedAfterEdit();
            if (result.changed) {
                edited_value        = presentation.float_display_mode == EditorFloatDisplayMode::RadiansAsDegrees
                                        ? math::radians(display_value)
                                        : display_value;
                result.edited_value = edited_value;
            }
            return result;
        }

        [[nodiscard]] PropertyInteraction drawVec3(PropertyGrid &grid, PropertyDrawSnapshot const &snapshot) {
            schema::PropertySchema const     &property     = snapshot.handle.property();
            EditorPropertyPresentation const &presentation = snapshot.handle.presentation();
            auto const                       *vec3_value   = std::get_if<schema::Vec3Value>(&snapshot.value);
            if (vec3_value == nullptr) {
                return {};
            }

            float               values[3]{vec3_value->x, vec3_value->y, vec3_value->z};
            PropertyInteraction result = handled(schema::Vec3Value{values[0], values[1], values[2]});
            result.changed             = grid.dragFloat3(
                property.ui.label.data(),
                imguiId(property).c_str(),
                values,
                presentation.drag_speed
            );
            result.activated              = ImGui::IsItemActivated();
            result.deactivated_after_edit = ImGui::IsItemDeactivatedAfterEdit();
            result.edited_value           = schema::Vec3Value{values[0], values[1], values[2]};
            return result;
        }

        [[nodiscard]] PropertyInteraction drawColor3(PropertyGrid &grid, PropertyDrawSnapshot const &snapshot) {
            schema::PropertySchema const &property    = snapshot.handle.property();
            auto const                   *color_value = std::get_if<schema::Color3Value>(&snapshot.value);
            if (color_value == nullptr) {
                return {};
            }

            float               values[3]{color_value->r, color_value->g, color_value->b};
            PropertyInteraction result = handled(schema::Color3Value{values[0], values[1], values[2]});
            if (!grid.beginRow(property.ui.label.data())) {
                return result;
            }

            std::string const id = imguiId(property);
            grid.prepareControl();
            result.changed                = ImGui::ColorEdit3(id.c_str(), values);
            result.activated              = ImGui::IsItemActivated();
            result.deactivated_after_edit = ImGui::IsItemDeactivatedAfterEdit();
            result.edited_value           = schema::Color3Value{values[0], values[1], values[2]};
            grid.endRow();
            return result;
        }

        [[nodiscard]] PropertyInteraction drawString(PropertyGrid &grid, PropertyDrawSnapshot const &snapshot) {
            schema::PropertySchema const &property     = snapshot.handle.property();
            auto const                   *string_value = std::get_if<std::string>(&snapshot.value);
            if (string_value == nullptr) {
                return {};
            }

            PropertyInteraction result = handled(*string_value);
            if (!grid.beginRow(property.ui.label.data())) {
                return result;
            }

            std::array<char, 256> buffer{};
            std::snprintf(buffer.data(), buffer.size(), "%s", string_value->c_str());
            std::string const id = imguiId(property);
            grid.prepareControl();
            result.changed                = ImGui::InputText(id.c_str(), buffer.data(), buffer.size());
            result.activated              = ImGui::IsItemActivated();
            result.deactivated_after_edit = ImGui::IsItemDeactivatedAfterEdit();
            if (result.changed) {
                result.edited_value = std::string{buffer.data()};
            }
            grid.endRow();
            return result;
        }

        [[nodiscard]] PropertyInteraction drawEnum(PropertyGrid &grid, PropertyDrawSnapshot const &snapshot) {
            schema::PropertySchema const &property   = snapshot.handle.property();
            auto const                   *enum_value = std::get_if<schema::EnumValue>(&snapshot.value);
            if (enum_value == nullptr) {
                return {};
            }

            PropertyInteraction result = handled(*enum_value);
            if (!grid.beginRow(property.ui.label.data())) {
                return result;
            }

            int current_index = 0;
            for (int index = 0; index < static_cast<int>(property.enum_options.size()); ++index) {
                if (property.enum_options[static_cast<std::size_t>(index)].id == enum_value->id) {
                    current_index = index;
                    break;
                }
            }

            grid.prepareControl();
            if (ImGui::BeginCombo(
                    imguiId(property).c_str(),
                    property.enum_options[static_cast<std::size_t>(current_index)].label.data()
                )) {
                for (int index = 0; index < static_cast<int>(property.enum_options.size()); ++index) {
                    schema::EnumOptionDesc const &option =
                        property.enum_options[static_cast<std::size_t>(index)];
                    bool const selected = index == current_index;
                    if (ImGui::Selectable(option.label.data(), selected)) {
                        current_index  = index;
                        result.changed = true;
                    }
                    if (selected) {
                        ImGui::SetItemDefaultFocus();
                    }
                }
                ImGui::EndCombo();
            }
            grid.endRow();

            schema::EnumOptionDesc const &option =
                property.enum_options[static_cast<std::size_t>(current_index)];
            result.edited_value = schema::EnumValue{std::string{option.id}};
            return result;
        }

        [[nodiscard]] PropertyInteraction drawReadonly(PropertyGrid &grid, PropertyDrawSnapshot const &snapshot) {
            schema::PropertySchema const &property = snapshot.handle.property();
            PropertyInteraction           result   = handled(snapshot.value);
            if (auto const *float_value = std::get_if<core::f32>(&snapshot.value)) {
                grid.textValue(property.ui.label.data(), std::to_string(*float_value));
            } else if (auto const *string_value = std::get_if<std::string>(&snapshot.value)) {
                grid.textValue(property.ui.label.data(), *string_value);
            } else if (auto const *enum_value = std::get_if<schema::EnumValue>(&snapshot.value)) {
                grid.textValue(property.ui.label.data(), enum_value->id);
            }
            return result;
        }

        [[nodiscard]] PropertyInteraction drawAssetPicker(PropertyGrid &grid, PropertyDrawSnapshot const &snapshot) {
            schema::PropertySchema const     &property     = snapshot.handle.property();
            EditorPropertyPresentation const &presentation = snapshot.handle.presentation();
            if (!presentation.asset_ref.has_value()) {
                return {};
            }

            auto const *asset_ref = std::get_if<schema::AssetRefValue>(&snapshot.value);
            if (asset_ref == nullptr) {
                return {};
            }

            std::string const field_text = assetRefFieldText(*asset_ref, presentation);

            PropertyInteraction result = handled(snapshot.value);
            if (!grid.beginRow(property.ui.label.data())) {
                return result;
            }

            std::string const button_id = std::string{presentation.asset_ref->drop_label} + imguiId(property);
            ImGui::Button(button_id.c_str(), ImVec2{-FLT_MIN, 0.0F});
            if (ImGui::BeginDragDropTarget()) {
                ImGuiPayload const *payload =
                    ImGui::AcceptDragDropPayload(presentation.asset_ref->accepted_payload_type.data());
                if (acceptsAssetPayload(presentation, payload)) {
                    auto const *asset_payload = static_cast<AssetDragPayload const *>(payload->Data);
                    if (payloadHasUri(*asset_payload)) {
                        result.changed      = true;
                        result.edited_value = schema::AssetRefValue{
                            .uri = asset_payload->canonical_uri,
                            .id  = asset_payload->id.value,
                        };
                        result.frame_static_mesh_after_commit = property.id == "scene.static_mesh.mesh";
                    }
                }
                ImGui::EndDragDropTarget();
            }

            ImGui::TextWrapped("%s", field_text.c_str());
            grid.endRow();
            return result;
        }

        constexpr std::array<EditorPropertyDrawerDesc, 8> kDrawers{
            EditorPropertyDrawerDesc{
                                     EditorPropertyDrawerKey{schema::PropertyValueKind::Bool, schema::PropertyUiControl::Checkbox},
                                     drawBool,
                                     },
            EditorPropertyDrawerDesc{
                                     EditorPropertyDrawerKey{schema::PropertyValueKind::Float, schema::PropertyUiControl::DragFloat},
                                     drawFloat,
                                     },
            EditorPropertyDrawerDesc{
                                     EditorPropertyDrawerKey{schema::PropertyValueKind::Vec3, schema::PropertyUiControl::DragVec3},
                                     drawVec3,
                                     },
            EditorPropertyDrawerDesc{
                                     EditorPropertyDrawerKey{schema::PropertyValueKind::Color3, schema::PropertyUiControl::ColorPicker},
                                     drawColor3,
                                     },
            EditorPropertyDrawerDesc{
                                     EditorPropertyDrawerKey{schema::PropertyValueKind::String, schema::PropertyUiControl::TextBox},
                                     drawString,
                                     },
            EditorPropertyDrawerDesc{
                                     EditorPropertyDrawerKey{schema::PropertyValueKind::Enum, schema::PropertyUiControl::ComboBox},
                                     drawEnum,
                                     },
            EditorPropertyDrawerDesc{
                                     EditorPropertyDrawerKey{
                                     schema::PropertyValueKind::AssetRef,
                                     schema::PropertyUiControl::AssetPicker,
                                     schema::PropertyEditPolicy::ReadWrite,
                                     true,
                                     },
                                     drawAssetPicker,
                                     },
            EditorPropertyDrawerDesc{
                                     EditorPropertyDrawerKey{schema::PropertyValueKind::Text, schema::PropertyUiControl::TextValue},
                                     drawReadonly,
                                     },
        };

    } // namespace

    std::string imguiId(schema::PropertySchema const &property) {
        return "##" + std::string{property.id};
    }

    EditorPropertyDrawerKey editorPropertyDrawerKeyFor(PropertyHandle const &handle) noexcept {
        EditorPropertyDrawerKey key{
            .value_kind         = handle.property().value_kind,
            .control            = handle.property().ui.control,
            .edit_policy        = handle.property().edit_policy,
            .has_asset_ref      = handle.presentation().asset_ref.has_value(),
            .float_display_mode = handle.presentation().float_display_mode,
        };
        if (key.control == schema::PropertyUiControl::Default) {
            key.control = schema::PropertyUiControl::TextValue;
        }
        return key;
    }

    EditorPropertyDrawerDesc const *editorPropertyDrawerFor(EditorPropertyDrawerKey const &key) noexcept {
        for (EditorPropertyDrawerDesc const &drawer: kDrawers) {
            if (drawer.key.control != key.control) {
                continue;
            }
            if (drawer.key.value_kind != key.value_kind && drawer.key.control != schema::PropertyUiControl::TextValue) {
                continue;
            }
            if (drawer.key.control == schema::PropertyUiControl::AssetPicker && !key.has_asset_ref) {
                continue;
            }
            if (key.edit_policy == schema::PropertyEditPolicy::Readonly &&
                drawer.key.control != schema::PropertyUiControl::TextValue) {
                continue;
            }
            if (key.control == schema::PropertyUiControl::TextValue ||
                key.control == schema::PropertyUiControl::Default) {
                return &drawer;
            }
            if (drawer.key.value_kind == key.value_kind) {
                return &drawer;
            }
        }
        if (key.edit_policy == schema::PropertyEditPolicy::Readonly) {
            for (EditorPropertyDrawerDesc const &drawer: kDrawers) {
                if (drawer.key.control == schema::PropertyUiControl::TextValue) {
                    return &drawer;
                }
            }
        }
        return nullptr;
    }

} // namespace delta::grfx::editor::imgui
