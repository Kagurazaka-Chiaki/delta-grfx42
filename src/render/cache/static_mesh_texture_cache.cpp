#include "render/cache/static_mesh_texture_cache.hpp"

#include "asset/asset_server.hpp"
#include "asset/texture/texture_asset.hpp"
#include "asset/texture/texture_loader.hpp"
#include "core/logger.hpp"
#include "core/result.hpp"
#include "render/resource/material.hpp"
#include "rhi/texture.hpp"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "image/pixel_format.hpp"

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] std::optional<rhi::TextureFormat> gpuTextureFormat(image::PixelFormat format) noexcept {
            switch (format) {
                case image::PixelFormat::R8G8B8A8Srgb:
                    return rhi::TextureFormat::R8G8B8A8Srgb;
                case image::PixelFormat::R8G8B8A8Unorm:
                    return rhi::TextureFormat::R8G8B8A8Unorm;
                case image::PixelFormat::Unknown:
                    return std::nullopt;
            }
            return std::nullopt;
        }

        [[nodiscard]] std::string textureCacheKey(
            asset::texture::TextureAssetRef const &texture,
            rhi::TextureFormat                     texture_format
        ) {
            std::string key = asset::texture::textureAssetCacheKey(texture);
            key += "#format=";
            key += rhi::textureFormatName(texture_format);
            return key;
        }

    } // namespace

    void StaticMeshTextureCache::initialize(asset::AssetServer const &asset_server) noexcept {
        asset_server_ = &asset_server;
    }

    void StaticMeshTextureCache::shutdown() {
        failed_texture_cache_keys_.clear();
        texture_cache_.clear();
        asset_server_ = nullptr;
    }

    rhi::Texture2D *StaticMeshTextureCache::resolveBaseColorTexture(MaterialDesc const &material) {
        if (!material.base_color_texture.has_value()) {
            return nullptr;
        }

        return resolveTexture(
            *material.base_color_texture,
            rhi::TextureFormat::R8G8B8A8Srgb,
            "base color"
        );
    }

    rhi::Texture2D *StaticMeshTextureCache::resolveMetallicRoughnessTexture(MaterialDesc const &material) {
        if (!material.metallic_roughness_texture.has_value()) {
            return nullptr;
        }

        return resolveTexture(
            *material.metallic_roughness_texture,
            rhi::TextureFormat::R8G8B8A8Unorm,
            "metallic-roughness"
        );
    }

    rhi::Texture2D *StaticMeshTextureCache::resolveNormalTexture(MaterialDesc const &material) {
        if (!material.normal_texture.has_value()) {
            return nullptr;
        }

        return resolveTexture(
            *material.normal_texture,
            rhi::TextureFormat::R8G8B8A8Unorm,
            "normal"
        );
    }

    rhi::Texture2D *StaticMeshTextureCache::resolveOcclusionTexture(MaterialDesc const &material) {
        if (!material.occlusion_texture.has_value()) {
            return nullptr;
        }

        return resolveTexture(
            *material.occlusion_texture,
            rhi::TextureFormat::R8G8B8A8Unorm,
            "occlusion"
        );
    }

    rhi::Texture2D *StaticMeshTextureCache::resolveEmissiveTexture(MaterialDesc const &material) {
        if (!material.emissive_texture.has_value()) {
            return nullptr;
        }

        return resolveTexture(
            *material.emissive_texture,
            rhi::TextureFormat::R8G8B8A8Srgb,
            "emissive"
        );
    }

    rhi::Texture2D *StaticMeshTextureCache::resolveTexture(
        asset::texture::TextureAssetRef const &texture_ref,
        rhi::TextureFormat                     texture_format,
        std::string_view                       usage_name
    ) {
        std::string const cache_key = textureCacheKey(texture_ref, texture_format);
        if (cache_key.empty() || failed_texture_cache_keys_.contains(cache_key)) {
            return nullptr;
        }

        auto const existing_texture = texture_cache_.find(cache_key);
        if (existing_texture != texture_cache_.end()) {
            return existing_texture->second.get();
        }

        if (asset_server_ == nullptr) {
            failed_texture_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Cannot load {} texture '{}': asset server is unavailable.", usage_name, cache_key);
            return nullptr;
        }

        asset::texture::TextureAssetLoader const     loader{*asset_server_};
        asset::texture::TextureAssetLoadResult const load_result = loader.load(texture_ref);
        if (!core::ok(load_result)) {
            failed_texture_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Failed to load {} texture '{}': {}", usage_name, cache_key, load_result.error().message);
            return nullptr;
        }

        std::optional<rhi::TextureFormat> const decoded_texture_format = gpuTextureFormat(load_result->format);
        if (!decoded_texture_format.has_value()) {
            failed_texture_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Failed to upload {} texture '{}': unsupported image pixel format.", usage_name, cache_key);
            return nullptr;
        }

        auto               texture       = std::make_unique<rhi::Texture2D>();
        core::Status const upload_status = texture->create(
            {
                .width           = load_result->width,
                .height          = load_result->height,
                .format          = texture_format,
                .pixels          = load_result->pixels.data(),
                .additional_mips = {},
                .generate_mips   = false,
            }
        );
        if (!core::ok(upload_status)) {
            failed_texture_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Failed to upload {} texture '{}': {}", usage_name, cache_key, upload_status.error().message);
            return nullptr;
        }

        rhi::Texture2D *result = texture.get();
        texture_cache_.insert_or_assign(cache_key, std::move(texture));
        return result;
    }

} // namespace delta::grfx::render
