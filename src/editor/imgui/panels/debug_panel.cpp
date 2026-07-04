#include "editor/imgui/panels/debug_panel.hpp"

#include "render/core/debug_options.hpp"
#include "render/debug/debug_texture_view_request.hpp"
#include "render/debug/frame_debug_snapshot.hpp"
#include "rhi/format.hpp"

#include <imgui.h>

#include <array>
#include <cstddef>
#include <optional>
#include <utility>

namespace delta::grfx::editor::imgui {
    namespace {

        constexpr std::array kDepthModeItems = {
            std::pair{render::DebugOverlayDepthMode::AlwaysVisible, "Always Visible"},
            std::pair{  render::DebugOverlayDepthMode::DepthTested,   "Depth Tested"},
        };

        constexpr std::array kShaderVariantItems = {
            std::pair{       render::StaticMeshShaderVariant::Primitive,          "Primitive"},
            std::pair{         render::StaticMeshShaderVariant::FlatLit,           "Flat Lit"},
            std::pair{             render::StaticMeshShaderVariant::Pbr,                "PBR"},
            std::pair{  render::StaticMeshShaderVariant::PbrReference03,    "PBR Reference03"},
            std::pair{render::StaticMeshShaderVariant::DebugNormalColor, "Debug Normal Color"},
        };

        constexpr std::array kRasterModeItems = {
            std::pair{    render::StaticMeshRasterMode::Solid,     "Solid"},
            std::pair{render::StaticMeshRasterMode::Wireframe, "Wireframe"},
        };

        constexpr std::array kPbrDebugModeItems = {
            std::pair{                render::PbrDebugMode::Final,                     "Final"},
            std::pair{       render::PbrDebugMode::DirectSpecular,           "Direct Specular"},
            std::pair{           render::PbrDebugMode::DiffuseIbl,               "Diffuse IBL"},
            std::pair{  render::PbrDebugMode::PrefilteredSpecular,      "Prefiltered Specular"},
            std::pair{         render::PbrDebugMode::SpecularBrdf,             "Specular BRDF"},
            std::pair{          render::PbrDebugMode::SpecularIbl,              "Specular IBL"},
            std::pair{render::PbrDebugMode::PrefilteredSpecularF0, "Prefiltered Specular * F0"},
            std::pair{       render::PbrDebugMode::SpecularWeight,           "Specular Weight"},
            std::pair{                   render::PbrDebugMode::F0,                        "F0"},
            std::pair{    render::PbrDebugMode::MetallicRoughness,        "Metallic Roughness"},
        };

        constexpr std::array kViewModeItems = {
            std::pair{   render::ViewDebugMode::SceneCamera,    "Scene Camera"},
            std::pair{render::ViewDebugMode::FixedTranslate, "Fixed Translate"},
        };

        constexpr std::array kProjectionModeItems = {
            std::pair{ render::ProjectionDebugMode::SceneCamera, "Scene Camera"},
            std::pair{render::ProjectionDebugMode::Orthographic, "Orthographic"},
            std::pair{    render::ProjectionDebugMode::Identity,     "Identity"},
        };

        constexpr std::array kCubemapFaceItems = {
            std::pair{render::CubemapFace::PositiveX, "Positive X"},
            std::pair{render::CubemapFace::NegativeX, "Negative X"},
            std::pair{render::CubemapFace::PositiveY, "Positive Y"},
            std::pair{render::CubemapFace::NegativeY, "Negative Y"},
            std::pair{render::CubemapFace::PositiveZ, "Positive Z"},
            std::pair{render::CubemapFace::NegativeZ, "Negative Z"},
        };

        [[nodiscard]] char const *debugResourceKindName(render::DebugInspectableResourceKind kind) noexcept {
            switch (kind) {
                case render::DebugInspectableResourceKind::Texture2D:
                    return "Texture2D";
                case render::DebugInspectableResourceKind::TextureCube:
                    return "TextureCube";
                case render::DebugInspectableResourceKind::Buffer:
                    return "Buffer";
            }

            return "Unknown";
        }

        [[nodiscard]] render::DebugTextureViewMode defaultTextureViewMode(
            render::DebugInspectableResourceDesc const &resource
        ) noexcept {
            if (rhi::isDepthTextureFormat(resource.format) || rhi::isDepthStencilTextureFormat(resource.format)) {
                return render::DebugTextureViewMode::Depth;
            }

            return render::DebugTextureViewMode::Rgb;
        }

        [[nodiscard]] std::optional<render::DebugInspectableResourceDesc> findDebugResource(
            render::FrameDebugSnapshot const &snapshot,
            render::DebugResourceId           resource_id
        ) {
            for (render::DebugInspectableResourceDesc const &resource: snapshot.resources) {
                if (resource.id == resource_id) {
                    return resource;
                }
            }

            return std::nullopt;
        }

        [[nodiscard]] render::DebugTextureViewRequest makeTextureViewRequest(
            render::DebugInspectableResourceDesc const &resource
        ) noexcept {
            render::DebugTextureViewRequest request;
            request.resource_id = resource.id;
            request.mode        = defaultTextureViewMode(resource);
            return request;
        }

        template<class T, std::size_t N>
        [[nodiscard]] bool drawEnumCombo(
            char const                                      *label,
            T                                               &value,
            std::array<std::pair<T, char const *>, N> const &items
        ) {
            char const *current_name = items.front().second;
            for (auto const &[item_value, item_name]: items) {
                if (item_value == value) {
                    current_name = item_name;
                    break;
                }
            }

            bool changed = false;
            if (ImGui::BeginCombo(label, current_name)) {
                for (auto const &[item_value, item_name]: items) {
                    bool const selected = item_value == value;
                    if (ImGui::Selectable(item_name, selected)) {
                        value   = item_value;
                        changed = true;
                    }
                    if (selected) {
                        ImGui::SetItemDefaultFocus();
                    }
                }
                ImGui::EndCombo();
            }
            return changed;
        }

    } // namespace

    DebugPanelReport DebugPanel::draw(
        render::RenderDebugOptions                     &debug_options,
        render::RenderOverlayOptions                   &overlay_options,
        render::FrameDebugSnapshot const               &frame_debug_snapshot,
        std::optional<render::DebugTextureViewRequest> &debug_texture_view_request
    ) {
        bool changed = false;

        if (!ImGui::Begin("Debug")) {
            ImGui::End();
            return {};
        }

        if (ImGui::CollapsingHeader("Overlay", ImGuiTreeNodeFlags_DefaultOpen)) {
            changed |= ImGui::Checkbox("World Axes", &overlay_options.show_world_axes);
            changed |= drawEnumCombo("World Axes Depth", overlay_options.world_axes_depth, kDepthModeItems);
            changed |= ImGui::Checkbox("Ground Grid", &overlay_options.show_ground_grid);
            changed |= drawEnumCombo("Ground Grid Depth", overlay_options.ground_grid_depth, kDepthModeItems);
        }

        if (ImGui::CollapsingHeader("Static Mesh", ImGuiTreeNodeFlags_DefaultOpen)) {
            changed |= drawEnumCombo("Shader", debug_options.static_mesh_shader, kShaderVariantItems);
            changed |= drawEnumCombo("PBR Debug", debug_options.pbr_debug_mode, kPbrDebugModeItems);
            changed |= drawEnumCombo("Raster", debug_options.static_mesh_raster, kRasterModeItems);
        }

        if (ImGui::CollapsingHeader("View", ImGuiTreeNodeFlags_DefaultOpen)) {
            changed |= drawEnumCombo("View Mode", debug_options.view, kViewModeItems);
            changed |= drawEnumCombo("Projection", debug_options.projection, kProjectionModeItems);
        }

        if (ImGui::CollapsingHeader("Frame Resources", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Text("Frame: %llu", static_cast<unsigned long long>(frame_debug_snapshot.frame_id));
            ImGui::Text("Resources: %llu", static_cast<unsigned long long>(frame_debug_snapshot.resources.size()));

            if (selected_debug_resource_id_.has_value() && !findDebugResource(frame_debug_snapshot, *selected_debug_resource_id_).has_value()) {
                selected_debug_resource_id_.reset();
                if (debug_texture_view_request.has_value()) {
                    debug_texture_view_request.reset();
                    changed = true;
                }
            }

            if (debug_texture_view_request.has_value()) {
                ImGui::Text("Selected: %llu", static_cast<unsigned long long>(debug_texture_view_request->resource_id));
                ImGui::SameLine();
                if (ImGui::Button("Clear Selection")) {
                    selected_debug_resource_id_.reset();
                    debug_texture_view_request.reset();
                    changed = true;
                }

                std::optional<render::DebugInspectableResourceDesc> const selected_resource =
                    findDebugResource(frame_debug_snapshot, debug_texture_view_request->resource_id);
                if (selected_resource.has_value() &&
                    selected_resource->kind == render::DebugInspectableResourceKind::TextureCube) {
                    changed |= drawEnumCombo("Face", debug_texture_view_request->face, kCubemapFaceItems);
                }
            }

            if (ImGui::BeginTable("FrameDebugResources", 7, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
                ImGui::TableSetupColumn("Id");
                ImGui::TableSetupColumn("Name");
                ImGui::TableSetupColumn("Kind");
                ImGui::TableSetupColumn("Format");
                ImGui::TableSetupColumn("Size");
                ImGui::TableSetupColumn("Layers");
                ImGui::TableSetupColumn("Mips");
                ImGui::TableHeadersRow();

                for (render::DebugInspectableResourceDesc const &resource: frame_debug_snapshot.resources) {
                    bool const selected = selected_debug_resource_id_.has_value() && *selected_debug_resource_id_ == resource.id;
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%llu", static_cast<unsigned long long>(resource.id));
                    ImGui::TableSetColumnIndex(1);
                    ImGui::PushID(static_cast<int>(resource.id));
                    if (ImGui::Selectable(resource.name.c_str(), selected, ImGuiSelectableFlags_SpanAllColumns)) {
                        selected_debug_resource_id_ = resource.id;
                        debug_texture_view_request  = makeTextureViewRequest(resource);
                        changed                     = true;
                    }
                    ImGui::PopID();
                    ImGui::TableSetColumnIndex(2);
                    ImGui::TextUnformatted(debugResourceKindName(resource.kind));
                    ImGui::TableSetColumnIndex(3);
                    ImGui::TextUnformatted(rhi::textureFormatName(resource.format));
                    ImGui::TableSetColumnIndex(4);
                    ImGui::Text("%u x %u", resource.width, resource.height);
                    ImGui::TableSetColumnIndex(5);
                    ImGui::Text("%u", resource.layers);
                    ImGui::TableSetColumnIndex(6);
                    ImGui::Text("%u", resource.mips);
                }

                ImGui::EndTable();
            }
        }

        ImGui::End();
        return DebugPanelReport{.changed = changed};
    }

} // namespace delta::grfx::editor::imgui
