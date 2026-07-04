#ifndef DELTA_GRFX_EDITOR_IMGUI_DRAG_DROP_ASSET_DRAG_PAYLOAD_HPP
#define DELTA_GRFX_EDITOR_IMGUI_DRAG_DROP_ASSET_DRAG_PAYLOAD_HPP

#include "asset/asset_id.hpp"

#include <cstddef>

namespace delta::grfx::editor::imgui {

    inline constexpr char        kAssetStaticMeshUriPayloadType[] = "DGRFX_STATIC_MESH_URI";
    inline constexpr char        kAssetModelUriPayloadType[]      = "DGRFX_MODEL_URI";
    inline constexpr char        kAssetMaterialUriPayloadType[]   = "DGRFX_MATERIAL_URI";
    inline constexpr char        kAssetTextureUriPayloadType[]    = "DGRFX_TEXTURE_URI";
    inline constexpr std::size_t kAssetDragPayloadUriCapacity     = 512;

    struct AssetDragPayload {
        asset::AssetId id;
        char           canonical_uri[kAssetDragPayloadUriCapacity] = {};
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_DRAG_DROP_ASSET_DRAG_PAYLOAD_HPP
