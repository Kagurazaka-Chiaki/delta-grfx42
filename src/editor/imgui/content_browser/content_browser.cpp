#include "editor/imgui/content_browser/content_browser.hpp"

#include "asset/asset_id.hpp"
#include "asset/asset_server.hpp"
#include "core/result.hpp"
#include "editor/imgui/content_browser/content_browser_types.hpp"
#include "editor/imgui/drag_drop/asset_drag_payload.hpp"

#include <imgui.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace delta::grfx::editor::imgui {
    namespace {

        constexpr float kSplitterWidth         = 6.0F;
        constexpr float kMinFolderPaneWidth    = 160.0F;
        constexpr float kMinAssetPaneWidth     = 280.0F;
        constexpr float kGridItemMinWidth      = 136.0F;
        constexpr float kGridItemMaxWidth      = 220.0F;
        constexpr float kGridItemGap           = 16.0F;
        constexpr float kGridLabelHeight       = 64.0F;
        constexpr float kGridLabelPadding      = 8.0F;
        constexpr char  kAssetDetailsPopupId[] = "ContentBrowserAssetDetails";

        [[nodiscard]] std::string currentUri(std::string const &relative_path) {
            if (relative_path.empty()) {
                return "content://";
            }

            return "content://" + relative_path;
        }

        [[nodiscard]] std::string parentPath(std::string const &relative_path) {
            std::size_t const separator_index = relative_path.find_last_of('/');
            if (separator_index == std::string::npos) {
                return {};
            }

            return relative_path.substr(0, separator_index);
        }

        [[nodiscard]] std::string nodeId(std::string const &relative_path) {
            return relative_path.empty() ? "content://" : "content://" + relative_path;
        }

        [[nodiscard]] std::string displayNameFromPath(std::string const &relative_path) {
            if (relative_path.empty()) {
                return "content://";
            }

            std::size_t const separator_index = relative_path.find_last_of('/');
            if (separator_index == std::string::npos) {
                return relative_path;
            }

            return relative_path.substr(separator_index + 1);
        }

        void drawAssetId(asset::AssetId id) {
            char buffer[32] = {};
            std::snprintf(buffer, sizeof(buffer), "0x%016llX", static_cast<unsigned long long>(id.value));
            ImGui::Text("AssetId: %s", buffer);
        }

        void drawCenteredText(
            ImDrawList &draw_list,
            char const *text,
            ImVec2      rect_min,
            ImVec2      rect_max,
            ImU32       color
        ) {
            ImVec2 const text_size = ImGui::CalcTextSize(text);
            ImVec2 const position{
                rect_min.x + ((rect_max.x - rect_min.x) - text_size.x) * 0.5F,
                rect_min.y + ((rect_max.y - rect_min.y) - text_size.y) * 0.5F,
            };
            draw_list.AddText(position, color, text);
        }

        void drawWrappedText(
            ImDrawList        &draw_list,
            std::string const &text,
            ImVec2             rect_min,
            ImVec2             rect_max,
            ImU32              color,
            float              wrap_width
        ) {
            draw_list.PushClipRect(rect_min, rect_max, true);
            draw_list.AddText(nullptr, 0.0F, rect_min, color, text.c_str(), nullptr, wrap_width);
            draw_list.PopClipRect();
        }

    } // namespace

    void ContentBrowserPanel::draw(asset::AssetServer const &asset_server) {
        drawToolbar(asset_server);
        ImGui::Separator();

        ImVec2 const available = ImGui::GetContentRegionAvail();
        float const  max_folder_width =
            std::max(kMinFolderPaneWidth, available.x - kMinAssetPaneWidth - kSplitterWidth);
        folder_pane_width_ = std::clamp(folder_pane_width_, kMinFolderPaneWidth, max_folder_width);

        if (ImGui::BeginChild("ContentBrowserFolders", ImVec2{folder_pane_width_, available.y}, true)) {
            drawFolderTree(asset_server);
        }
        ImGui::EndChild();

        ImGui::SameLine();
        drawSplitter(available.x, available.y);

        ImGui::SameLine();

        if (ImGui::BeginChild("ContentBrowserAssets", ImVec2{0.0F, available.y}, true)) {
            drawAssetGrid(asset_server);
        }
        ImGui::EndChild();

        drawItemPopup();
    }

    void ContentBrowserPanel::drawSplitter(float available_width, float available_height) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4{0.0F, 0.0F, 0.0F, 0.0F});
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4{0.35F, 0.35F, 0.35F, 0.35F});
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4{0.45F, 0.45F, 0.45F, 0.45F});
        ImGui::Button("##content-browser-splitter", ImVec2{kSplitterWidth, available_height});
        ImGui::PopStyleColor(3);

        bool const hovered = ImGui::IsItemHovered();
        bool const active  = ImGui::IsItemActive();
        if (hovered || active) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        }

        if (active) {
            float const max_folder_width =
                std::max(kMinFolderPaneWidth, available_width - kMinAssetPaneWidth - kSplitterWidth);
            folder_pane_width_ = std::clamp(
                folder_pane_width_ + ImGui::GetIO().MouseDelta.x,
                kMinFolderPaneWidth,
                max_folder_width
            );
        }
    }

    void ContentBrowserPanel::drawToolbar(asset::AssetServer const &asset_server) {
        asset::AssetRouteResult const content_root = asset_server.routeRoot("content");
        if (!core::ok(content_root)) {
            ImGui::TextDisabled("content:// is not mounted.");
            if (!content_root.error().message.empty()) {
                ImGui::TextWrapped("%s", content_root.error().message.c_str());
            }
            return;
        }

        if (ImGui::Button("Root")) {
            goToRoot();
        }
        ImGui::SameLine();

        bool const can_go_up = !current_relative_path_.empty();
        if (!can_go_up) {
            ImGui::BeginDisabled();
        }
        if (ImGui::Button("Up")) {
            goToParent();
        }
        if (!can_go_up) {
            ImGui::EndDisabled();
        }

        ImGui::SameLine();
        ImGui::Text("Path: %s", currentUri(current_relative_path_).c_str());
        ImGui::TextWrapped("Root: %s", content_root->root.string().c_str());
    }

    void ContentBrowserPanel::drawFolderTree(asset::AssetServer const &asset_server) {
        ImGui::TextDisabled("Folders");
        ImGui::Separator();
        drawDirectoryNode(asset_server, {});
    }

    void ContentBrowserPanel::drawDirectoryNode(
        asset::AssetServer const &asset_server,
        std::string const        &relative_path
    ) {
        asset::AssetDirectoryListResult const directory = asset_server.listDirectory("content", relative_path);
        if (!core::ok(directory)) {
            return;
        }

        bool const        selected = current_relative_path_ == relative_path;
        std::string const name     = displayNameFromPath(relative_path);
        std::string const id       = nodeId(relative_path);

        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
        if (selected) {
            flags |= ImGuiTreeNodeFlags_Selected;
        }

        bool has_child_directory = false;
        for (asset::AssetDirectoryEntry const &entry: directory->entries) {
            if (entry.directory) {
                has_child_directory = true;
                break;
            }
        }
        if (!has_child_directory) {
            flags |= ImGuiTreeNodeFlags_Leaf;
        }
        if (relative_path.empty()) {
            flags |= ImGuiTreeNodeFlags_DefaultOpen;
        }

        bool const opened = ImGui::TreeNodeEx(id.c_str(), flags, "%s", name.c_str());
        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
            enterDirectory(relative_path);
        }

        if (!opened) {
            return;
        }

        for (asset::AssetDirectoryEntry const &entry: directory->entries) {
            if (entry.directory) {
                drawDirectoryNode(asset_server, entry.relative_path);
            }
        }

        ImGui::TreePop();
    }

    void ContentBrowserPanel::drawAssetGrid(asset::AssetServer const &asset_server) {
        asset::AssetDirectoryListResult directory =
            asset_server.listDirectory("content", current_relative_path_);
        if (!core::ok(directory) && directory.error().code == core::ErrorCode::InvalidArgument) {
            current_relative_path_.clear();
            directory = asset_server.listDirectory("content");
        }

        if (!core::ok(directory)) {
            ImGui::TextDisabled("Failed to list content directory.");
            if (!directory.error().message.empty()) {
                ImGui::TextWrapped("%s", directory.error().message.c_str());
            }
            return;
        }

        if (directory->entries.empty()) {
            ImGui::TextDisabled("No content files found.");
            return;
        }

        float const available_width = std::max(1.0F, ImGui::GetContentRegionAvail().x);
        float const item_width      = calculateGridItemWidth(directory->entries);
        int const   column_count    = std::max(1, static_cast<int>(available_width / (item_width + kGridItemGap)));

        if (ImGui::BeginTable("ContentBrowserGrid", column_count, ImGuiTableFlags_SizingFixedFit)) {
            for (asset::AssetDirectoryEntry const &entry: directory->entries) {
                ImGui::TableNextColumn();
                drawAssetItem(entry, item_width);
            }

            ImGui::EndTable();
        }
    }

    void ContentBrowserPanel::drawAssetItem(asset::AssetDirectoryEntry const &entry, float item_width) {
        ImGui::PushID(entry.uri.c_str());

        bool const selected = selected_uri_ == entry.uri;
        if (selected) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        }

        ImVec2 const button_size{item_width, thumbnail_size_ + kGridLabelHeight};
        if (ImGui::Button("##asset-item", button_size)) {
            select(entry);
            popup_entry_ = entry;
            ImGui::OpenPopup(kAssetDetailsPopupId);
        }
        bool const item_hovered = ImGui::IsItemHovered();

        if (selected) {
            ImGui::PopStyleColor();
        }

        ImDrawList  *draw_list  = ImGui::GetWindowDrawList();
        ImU32 const  text_color = ImGui::GetColorU32(ImGuiCol_Text);
        ImVec2 const rect_min   = ImGui::GetItemRectMin();
        ImVec2 const rect_max   = ImGui::GetItemRectMax();
        ImVec2 const type_max{rect_max.x, rect_min.y + thumbnail_size_};
        drawCenteredText(*draw_list, displayTypeLabel(displayTypeFrom(entry)), rect_min, type_max, text_color);

        ImVec2 const label_min{
            rect_min.x + kGridLabelPadding,
            rect_min.y + thumbnail_size_ + 6.0F,
        };
        ImVec2 const label_max{
            rect_max.x - kGridLabelPadding,
            rect_max.y - 4.0F,
        };
        drawWrappedText(*draw_list, entry.name, label_min, label_max, text_color, label_max.x - label_min.x);

        if (item_hovered) {
            ImGui::BeginTooltip();
            ImGui::TextUnformatted(entry.name.c_str());
            ImGui::EndTooltip();
        }

        if (entry.directory && item_hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            enterDirectory(entry.relative_path);
        }

        bool const can_drag_static_mesh =
            isSupportedStaticMeshAsset(entry) && entry.uri.size() < kAssetDragPayloadUriCapacity;
        if (can_drag_static_mesh && ImGui::BeginDragDropSource()) {
            AssetDragPayload payload{.id = entry.id};
            std::memcpy(payload.canonical_uri, entry.uri.c_str(), entry.uri.size() + 1U);

            ImGui::SetDragDropPayload(kAssetStaticMeshUriPayloadType, &payload, sizeof(payload));
            ImGui::TextUnformatted(entry.name.c_str());
            ImGui::TextWrapped("%s", entry.uri.c_str());
            ImGui::EndDragDropSource();
        }

        bool const can_drag_model = isSupportedModelAsset(entry) && entry.uri.size() < kAssetDragPayloadUriCapacity;
        if (can_drag_model && ImGui::BeginDragDropSource()) {
            AssetDragPayload payload{.id = entry.id};
            std::memcpy(payload.canonical_uri, entry.uri.c_str(), entry.uri.size() + 1U);

            ImGui::SetDragDropPayload(kAssetModelUriPayloadType, &payload, sizeof(payload));
            ImGui::TextUnformatted(entry.name.c_str());
            ImGui::TextWrapped("%s", entry.uri.c_str());
            ImGui::EndDragDropSource();
        }

        bool const can_drag_material =
            isSupportedMaterialAsset(entry) && entry.uri.size() < kAssetDragPayloadUriCapacity;
        if (can_drag_material && ImGui::BeginDragDropSource()) {
            AssetDragPayload payload{.id = entry.id};
            std::memcpy(payload.canonical_uri, entry.uri.c_str(), entry.uri.size() + 1U);

            ImGui::SetDragDropPayload(kAssetMaterialUriPayloadType, &payload, sizeof(payload));
            ImGui::TextUnformatted(entry.name.c_str());
            ImGui::TextWrapped("%s", entry.uri.c_str());
            ImGui::EndDragDropSource();
        }

        bool const can_drag_texture =
            isSupportedTextureAsset(entry) && entry.uri.size() < kAssetDragPayloadUriCapacity;
        if (can_drag_texture && ImGui::BeginDragDropSource()) {
            AssetDragPayload payload{.id = entry.id};
            std::memcpy(payload.canonical_uri, entry.uri.c_str(), entry.uri.size() + 1U);

            ImGui::SetDragDropPayload(kAssetTextureUriPayloadType, &payload, sizeof(payload));
            ImGui::TextUnformatted(entry.name.c_str());
            ImGui::TextWrapped("%s", entry.uri.c_str());
            ImGui::EndDragDropSource();
        }

        ImGui::PopID();
    }

    void ContentBrowserPanel::drawItemPopup() {
        if (!popup_entry_.has_value()) {
            return;
        }

        if (!ImGui::BeginPopup(kAssetDetailsPopupId)) {
            return;
        }

        asset::AssetDirectoryEntry const &entry = *popup_entry_;
        AssetDisplayType const            type  = displayTypeFrom(entry);

        ImGui::Text("Name: %s", entry.name.c_str());
        ImGui::Text("Type: %s", displayTypeLabel(type));
        ImGui::TextWrapped("URI: %s", entry.uri.c_str());
        drawAssetId(entry.id);
        ImGui::TextWrapped("Relative path: %s", entry.relative_path.c_str());
        ImGui::Text("Size bytes: %llu", static_cast<unsigned long long>(entry.size_bytes));
        if (ImGui::Button("Copy URI")) {
            ImGui::SetClipboardText(entry.uri.c_str());
        }

        ImGui::EndPopup();
    }

    float ContentBrowserPanel::calculateGridItemWidth(
        std::vector<asset::AssetDirectoryEntry> const &entries
    ) const {
        float item_width = std::max(kGridItemMinWidth, thumbnail_size_ + 48.0F);

        for (asset::AssetDirectoryEntry const &entry: entries) {
            float const text_width = ImGui::CalcTextSize(entry.name.c_str()).x + (kGridLabelPadding * 2.0F);
            item_width             = std::max(item_width, text_width);
        }

        return std::clamp(item_width, kGridItemMinWidth, kGridItemMaxWidth);
    }

    void ContentBrowserPanel::select(asset::AssetDirectoryEntry const &entry) {
        selected_uri_          = entry.uri;
        selected_id_           = entry.id;
        selected_is_directory_ = entry.directory;
    }

    void ContentBrowserPanel::enterDirectory(std::string relative_path) {
        current_relative_path_ = std::move(relative_path);
        selected_uri_.clear();
        selected_id_           = {};
        selected_is_directory_ = false;
    }

    void ContentBrowserPanel::goToRoot() {
        current_relative_path_.clear();
        selected_uri_.clear();
        selected_id_           = {};
        selected_is_directory_ = false;
    }

    void ContentBrowserPanel::goToParent() {
        current_relative_path_ = parentPath(current_relative_path_);
        selected_uri_.clear();
        selected_id_           = {};
        selected_is_directory_ = false;
    }

} // namespace delta::grfx::editor::imgui
