#ifndef DELTA_GRFX_RENDER_IBL_SKYBOX_FACES_HPP
#define DELTA_GRFX_RENDER_IBL_SKYBOX_FACES_HPP

#include "asset/texture/texture_asset.hpp"
#include "core/types.hpp"
#include "render/ibl/cubemap_face.hpp"
#include "render/item/skybox_item.hpp"
#include "rhi/texture.hpp"

#include <array>
#include <string>

namespace delta::grfx::render {

    struct LoadedSkyboxFaces {
        std::array<asset::texture::TextureAsset, kCubemapFaceCount> faces;
        rhi::Extent2D                                               extent;
    };

    [[nodiscard]] std::array<asset::texture::TextureAssetRef, kCubemapFaceCount> skyboxFaces(
        SkyboxRenderItem const &skybox
    );

    [[nodiscard]] std::string skyboxTextureCacheKey(SkyboxRenderItem const &skybox);

    [[nodiscard]] rhi::TextureD4Transform skyboxFaceTransform(core::usize face_index) noexcept;

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_IBL_SKYBOX_FACES_HPP
