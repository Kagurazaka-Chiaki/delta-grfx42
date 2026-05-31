#ifndef DELTA_GRFX_EDITOR_IMGUI_CONTENT_BROWSER_CONTENT_BROWSER_TYPES_HPP
#define DELTA_GRFX_EDITOR_IMGUI_CONTENT_BROWSER_CONTENT_BROWSER_TYPES_HPP

#include "asset/asset_server.hpp"

namespace delta::grfx::editor::imgui {

    enum class AssetDisplayType {
        Directory,
        Shader,
        Image,
        Model,
        Material,
        Text,
        File,
        UnKnown
    };

    [[nodiscard]] AssetDisplayType displayTypeFrom(asset::AssetDirectoryEntry const &entry);
    [[nodiscard]] char const      *displayTypeLabel(AssetDisplayType type) noexcept;
    [[nodiscard]] bool             isSupportedStaticMeshAsset(asset::AssetDirectoryEntry const &entry);
    [[nodiscard]] bool             isSupportedModelAsset(asset::AssetDirectoryEntry const &entry);
    [[nodiscard]] bool             isSupportedMaterialAsset(asset::AssetDirectoryEntry const &entry);
    [[nodiscard]] bool             isSupportedTextureAsset(asset::AssetDirectoryEntry const &entry);

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_CONTENT_BROWSER_CONTENT_BROWSER_TYPES_HPP
