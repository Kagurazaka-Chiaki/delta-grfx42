#include "editor/imgui/inspectors/material_inspector.hpp"

#include "asset/asset_server.hpp"
#include "asset/builtin/catalog.hpp"
#include "asset/material/material_asset.hpp"
#include "asset/material/material_loader.hpp"
#include "core/result.hpp"
#include "editor/imgui/widgets/property_grid.hpp"
#include "math/vector.hpp"
#include "render/resource/material.hpp"

#include <imgui.h>

#include <string>
#include <string_view>

namespace delta::grfx::editor::imgui {
    namespace {

        [[nodiscard]] char const *materialAlphaModeName(asset::material::MaterialAlphaMode mode) noexcept {
            switch (mode) {
                case asset::material::MaterialAlphaMode::Opaque:
                    return "Opaque";
                case asset::material::MaterialAlphaMode::Masked:
                    return "Masked";
                case asset::material::MaterialAlphaMode::Blend:
                    return "Blend";
            }
            return "Unknown";
        }

        [[nodiscard]] std::string materialRefFieldText(asset::material::MaterialAssetRef const &material) {
            if (material.canonical_uri == asset::builtin::kDefaultMaterialUri) {
                return std::string{asset::builtin::kDefaultMaterialUri};
            }

            if (material.asset_id.isValid()) {
                return material.canonical_uri.empty() ? "<empty material URI>" : material.canonical_uri;
            }

            return "<builtin default>";
        }

        void drawMaterialRef(asset::material::MaterialAssetRef const &material, PropertyGrid &grid) {
            std::string const field_text = materialRefFieldText(material);
            grid.wrappedValue("Material Ref", field_text);
            if (material.asset_id.isValid()) {
                grid.textValue("Asset Id", std::to_string(static_cast<unsigned long long>(material.asset_id.value)));
            } else {
                grid.disabledValue("Asset Id", "<builtin fallback>");
            }
        }

        void drawReadOnlyMaterialPreview(
            asset::material::MaterialAsset const &material,
            std::string_view                      error_message,
            PropertyGrid                         &grid
        ) {
            if (!error_message.empty()) {
                grid.errorValue("Resolve Error", error_message);
                grid.disabledValue("Fallback", "Showing builtin fallback preview.");
            }
            grid.textValue("Name", material.name.empty() ? "<unnamed>" : material.name);
            if (grid.beginRow("Base Color")) {
                ImGui::Text(
                    "%.3f, %.3f, %.3f, %.3f",
                    material.base_color.x,
                    material.base_color.y,
                    material.base_color.z,
                    material.base_color.w
                );
                ImGui::ColorButton(
                    "##ResolvedMaterialBaseColor",
                    ImVec4{material.base_color.x, material.base_color.y, material.base_color.z, material.base_color.w},
                    ImGuiColorEditFlags_NoTooltip,
                    ImVec2{ImGui::GetFontSize() * 1.5F, ImGui::GetFontSize() * 1.5F}
                );
                grid.endRow();
            }
            grid.textValue("Alpha Mode", materialAlphaModeName(material.alpha_mode));
        }

    } // namespace

    MaterialInspectorResult MaterialInspector::draw(
        asset::material::MaterialAssetRef const &material_ref,
        asset::AssetServer const                &asset_server
    ) {
        MaterialInspectorResult result{};
        PropertyGrid            grid{"MaterialPropertyGrid"};
        if (!grid.begin()) {
            return result;
        }

        drawMaterialRef(material_ref, grid);
        if (material_ref.canonical_uri.empty() || material_ref.canonical_uri == asset::builtin::kDefaultMaterialUri) {
            drawReadOnlyMaterialPreview(
                asset::material::makeBuiltinMaterialAsset(asset::material::BuiltinMaterialAssetKind::Default),
                {},
                grid
            );
            grid.end();
            return result;
        }

        DraftState &state = draftFor(material_ref.canonical_uri, asset_server);
        drawEditableMaterial(material_ref.canonical_uri, state, asset_server, result, grid);
        grid.end();
        return result;
    }

    MaterialInspector::DraftState &MaterialInspector::draftFor(
        std::string const        &material_uri,
        asset::AssetServer const &asset_server
    ) {
        auto [state_it, inserted] = draft_states_.try_emplace(material_uri);
        if (inserted) {
            (void) reloadDraftFromFile(material_uri, asset_server, state_it->second);
        }
        return state_it->second;
    }

    void MaterialInspector::drawEditableMaterial(
        std::string const        &material_uri,
        DraftState               &state,
        asset::AssetServer const &asset_server,
        MaterialInspectorResult  &result,
        PropertyGrid             &grid
    ) {
        if (!state.load_error.empty()) {
            grid.errorValue("Resolve Error", state.load_error);
            grid.disabledValue("Runtime Preview", "Keeping current runtime preview.");
        }

        grid.textValue("Name", state.asset.name.empty() ? "<unnamed>" : state.asset.name);
        float base_color[4]{
            state.asset.base_color.x,
            state.asset.base_color.y,
            state.asset.base_color.z,
            state.asset.base_color.w,
        };
        if (grid.colorEdit4("Base Color", "##MaterialBaseColor", base_color)) {
            state.asset.base_color = math::Vec4{base_color[0], base_color[1], base_color[2], base_color[3]};
            state.has_override     = true;
            result.action          = MaterialOverrideAction::Set;
            result.material_uri    = material_uri;
            result.material_desc   = render::materialDescFrom(state.asset);
        }

        grid.textValue("Alpha Mode", materialAlphaModeName(state.asset.alpha_mode));
        if (state.has_override) {
            grid.disabledValue("Override", "Runtime override active. File is unchanged.");
        }

        if (grid.button("Action", "Reload##MaterialReload")) {
            if (reloadDraftFromFile(material_uri, asset_server, state)) {
                state.has_override   = false;
                result.action        = MaterialOverrideAction::Clear;
                result.material_uri  = material_uri;
                result.material_desc = {};
            }
        }
    }

    bool MaterialInspector::reloadDraftFromFile(
        std::string_view          material_uri,
        asset::AssetServer const &asset_server,
        DraftState               &state
    ) {
        asset::material::MaterialAssetLoader const     loader{asset_server};
        asset::material::MaterialAssetLoadResult const load_result = loader.load(material_uri);
        if (!core::ok(load_result)) {
            state.load_error = load_result.error().message;
            if (!state.file_loaded && !state.has_override) {
                state.asset = asset::material::makeBuiltinMaterialAsset(asset::material::BuiltinMaterialAssetKind::Default);
            }
            return false;
        }

        state.asset = load_result->asset;
        state.load_error.clear();
        state.file_loaded = true;
        return true;
    }

} // namespace delta::grfx::editor::imgui
