#ifndef DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_MATERIAL_INSPECTOR_HPP
#define DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_MATERIAL_INSPECTOR_HPP

#include "asset/material/material_asset.hpp"
#include "editor/imgui/inspectors/property_schema_inspector_result.hpp"
#include "render/resource/material.hpp"

#include <string>
#include <string_view>
#include <unordered_map>

namespace delta::grfx::asset {
    class AssetServer;
}

namespace delta::grfx::editor::imgui {
    class PropertyGrid;

    struct MaterialInspectorResult {
        MaterialOverrideAction action = MaterialOverrideAction::None;
        std::string            material_uri;
        render::MaterialDesc   material_desc;
    };

    // StaticMesh material runtime override section 的复杂 UI helper。
    // 它维护 material draft、reload 和 transient preview 输出；不负责 schema property 持久化，
    // 也不直接写 scene component 或 material 文件。
    class MaterialInspector {
      public:
        [[nodiscard]] MaterialInspectorResult draw(
            asset::material::MaterialAssetRef const &material_ref,
            asset::AssetServer const                &asset_server
        );

      private:
        struct DraftState {
            asset::material::MaterialAsset asset;
            std::string                    load_error;
            bool                           file_loaded  = false;
            bool                           has_override = false;
        };

        [[nodiscard]] DraftState &draftFor(std::string const &material_uri, asset::AssetServer const &asset_server);
        [[nodiscard]] bool        reloadDraftFromFile(
            std::string_view          material_uri,
            asset::AssetServer const &asset_server,
            DraftState               &state
        );
        void drawEditableMaterial(
            std::string const        &material_uri,
            DraftState               &state,
            asset::AssetServer const &asset_server,
            MaterialInspectorResult  &result,
            PropertyGrid             &grid
        );

        std::unordered_map<std::string, DraftState> draft_states_;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_MATERIAL_INSPECTOR_HPP
