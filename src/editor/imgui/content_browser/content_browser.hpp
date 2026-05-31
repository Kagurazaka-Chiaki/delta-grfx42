#ifndef DELTA_GRFX_EDITOR_IMGUI_CONTENT_BROWSER_CONTENT_BROWSER_HPP
#define DELTA_GRFX_EDITOR_IMGUI_CONTENT_BROWSER_CONTENT_BROWSER_HPP

#include "asset/asset_server.hpp"

#include <optional>
#include <string>
#include <vector>

namespace delta::grfx::editor::imgui {

    class ContentBrowserPanel {
      public:
        void draw(asset::AssetServer const &asset_server);

      private:
        void                drawToolbar(asset::AssetServer const &asset_server);
        void                drawFolderTree(asset::AssetServer const &asset_server);
        void                drawSplitter(float available_width, float available_height);
        void                drawDirectoryNode(asset::AssetServer const &asset_server, std::string const &relative_path);
        void                drawAssetGrid(asset::AssetServer const &asset_server);
        void                drawAssetItem(asset::AssetDirectoryEntry const &entry, float item_width);
        void                drawItemPopup();
        [[nodiscard]] float calculateGridItemWidth(
            std::vector<asset::AssetDirectoryEntry> const &entries
        ) const;

        void select(asset::AssetDirectoryEntry const &entry);
        void enterDirectory(std::string relative_path);
        void goToRoot();
        void goToParent();

        std::string                               current_relative_path_;
        std::string                               selected_uri_;
        asset::AssetId                            selected_id_;
        bool                                      selected_is_directory_ = false;
        float                                     folder_pane_width_     = 240.0F;
        float                                     thumbnail_size_        = 88.0F;
        std::optional<asset::AssetDirectoryEntry> popup_entry_;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_CONTENT_BROWSER_CONTENT_BROWSER_HPP
