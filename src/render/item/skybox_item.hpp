#ifndef DELTA_GRFX_RENDER_ITEM_SKYBOX_ITEM_HPP
#define DELTA_GRFX_RENDER_ITEM_SKYBOX_ITEM_HPP

#include "asset/texture/texture_asset.hpp"

#include "feature/skybox/component.hpp"

namespace delta::grfx::render {

    struct SkyboxRenderItem {
        bool                            enabled = true;
        scene::SkyboxFaceSet            faces   = scene::defaultSkyboxFaceSet();
        asset::texture::TextureAssetRef environment_map;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_ITEM_SKYBOX_ITEM_HPP
