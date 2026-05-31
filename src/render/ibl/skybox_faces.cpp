#include "render/ibl/skybox_faces.hpp"

#include "asset/texture/texture_asset.hpp"

namespace delta::grfx::render {

    std::array<asset::texture::TextureAssetRef, kCubemapFaceCount> skyboxFaces(
        SkyboxRenderItem const &skybox
    ) {
        return {
            skybox.faces.left,
            skybox.faces.right,
            skybox.faces.top,
            skybox.faces.bottom,
            skybox.faces.front,
            skybox.faces.back,
        };
    }

    std::string skyboxTextureCacheKey(SkyboxRenderItem const &skybox) {
        if (!skybox.environment_map.canonical_uri.empty()) {
            std::string key = "environment:";
            key += asset::texture::textureAssetCacheKey(skybox.environment_map);
            return key;
        }

        std::string key;
        for (asset::texture::TextureAssetRef const &face: skyboxFaces(skybox)) {
            key += asset::texture::textureAssetCacheKey(face);
            key += '|';
        }
        return key;
    }

    rhi::TextureD4Transform skyboxFaceTransform(core::usize face_index) noexcept {
        switch (face_index) {
            case 0U:
            case 1U:
                return rhi::TextureD4Transform::Identity;
            case 2U:
            case 3U:
                return rhi::TextureD4Transform::RotateCw180;
            case 4U:
            case 5U:
                return rhi::TextureD4Transform::Identity;
            default:
                return rhi::TextureD4Transform::Identity;
        }
    }

} // namespace delta::grfx::render
