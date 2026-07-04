#include "editor/imgui/panels/content_panel.hpp"

#include "asset/asset_server.hpp"

#include <imgui.h>

namespace delta::grfx::editor::imgui {

    void ContentPanel::draw(asset::AssetServer const &asset_server) {
        ImGui::Begin("Content");
        browser_.draw(asset_server);
        ImGui::End();
    }

} // namespace delta::grfx::editor::imgui
