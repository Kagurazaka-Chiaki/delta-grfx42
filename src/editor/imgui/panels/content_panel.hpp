#ifndef DELTA_GRFX_EDITOR_IMGUI_PANELS_CONTENT_PANEL_HPP
#define DELTA_GRFX_EDITOR_IMGUI_PANELS_CONTENT_PANEL_HPP

#include "asset/asset_server.hpp"
#include "editor/imgui/content_browser/content_browser.hpp"

namespace delta::grfx::editor::imgui {

    class ContentPanel {
      public:
        void draw(asset::AssetServer const &asset_server);

      private:
        ContentBrowserPanel browser_;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_PANELS_CONTENT_PANEL_HPP
