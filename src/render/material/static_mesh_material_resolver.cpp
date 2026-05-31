#include "render/material/static_mesh_material_resolver.hpp"

#include "asset/asset_server.hpp"
#include "asset/builtin/catalog.hpp"
#include "asset/material/material_asset.hpp"
#include "asset/material/material_loader.hpp"
#include "core/logger.hpp"
#include "core/result.hpp"
#include "render/resource/material.hpp"

#include <string>
#include <string_view>
#include <utility>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] MaterialDesc defaultMaterialDesc() {
            return materialDescFrom(asset::material::makeBuiltinMaterialAsset(asset::material::BuiltinMaterialAssetKind::Default));
        }

    } // namespace

    void StaticMeshMaterialResolver::initialize(asset::AssetServer const &asset_server) noexcept {
        asset_server_ = &asset_server;
    }

    void StaticMeshMaterialResolver::shutdown() {
        material_overrides_.clear();
        failed_material_cache_keys_.clear();
        material_cache_.clear();
        asset_server_ = nullptr;
    }

    void StaticMeshMaterialResolver::setOverride(std::string canonical_uri, MaterialDesc const &desc) {
        if (canonical_uri.empty()) {
            return;
        }

        failed_material_cache_keys_.erase(canonical_uri);
        material_overrides_.insert_or_assign(std::move(canonical_uri), desc);
    }

    void StaticMeshMaterialResolver::clearOverride(std::string_view canonical_uri) {
        if (canonical_uri.empty()) {
            return;
        }

        std::string const cache_key{canonical_uri};
        material_overrides_.erase(cache_key);
        failed_material_cache_keys_.erase(cache_key);
    }

    MaterialDesc StaticMeshMaterialResolver::resolve(asset::material::MaterialAssetRef const &material) {
        std::string const &cache_key = material.canonical_uri;
        if (cache_key.empty() || cache_key == asset::builtin::kDefaultMaterialUri) {
            return defaultMaterialDesc();
        }

        if (auto const override_material = material_overrides_.find(cache_key);
            override_material != material_overrides_.end()) {
            return override_material->second;
        }

        if (failed_material_cache_keys_.contains(cache_key)) {
            return defaultMaterialDesc();
        }

        auto existing_material = material_cache_.find(cache_key);
        if (existing_material != material_cache_.end()) {
            MaterialCacheEntry           &cache_entry  = existing_material->second;
            asset::AssetReloadState const reload_state = cache_entry.reload_tracker.poll();
            if (reload_state == asset::AssetReloadState::Unchanged ||
                reload_state == asset::AssetReloadState::Untracked ||
                reload_state == asset::AssetReloadState::Unresolved) {
                return cache_entry.desc;
            }

            if (reload_state == asset::AssetReloadState::Missing) {
                if (!cache_entry.reload_failure_logged) {
                    DELTA_GRFX_LOG_ERROR("Cannot reload material '{}': asset file is missing.", cache_key);
                    cache_entry.reload_failure_logged = true;
                }
                cache_entry.reload_tracker.acceptCurrentTimestamp();
                return cache_entry.desc;
            }

            if (asset_server_ == nullptr) {
                if (!cache_entry.reload_failure_logged) {
                    DELTA_GRFX_LOG_ERROR("Cannot reload material '{}': asset server is unavailable.", cache_key);
                    cache_entry.reload_failure_logged = true;
                }
                cache_entry.reload_tracker.acceptCurrentTimestamp();
                return cache_entry.desc;
            }

            asset::material::MaterialAssetLoader const     loader{*asset_server_};
            asset::material::MaterialAssetLoadResult const load_result = loader.load(cache_key);
            if (!core::ok(load_result)) {
                if (!cache_entry.reload_failure_logged) {
                    DELTA_GRFX_LOG_ERROR(
                        "Failed to reload material '{}': {}",
                        cache_key,
                        load_result.error().message
                    );
                    cache_entry.reload_failure_logged = true;
                }
                cache_entry.reload_tracker.acceptCurrentTimestamp();
                return cache_entry.desc;
            }

            cache_entry = MaterialCacheEntry{
                .desc           = materialDescFrom(load_result->asset),
                .reload_tracker = {},
            };
            core::Status const reload_track_status = cache_entry.reload_tracker.track(*asset_server_, cache_key);
            if (!core::ok(reload_track_status)) {
                cache_entry.reload_tracker.reset();
            }
            return cache_entry.desc;
        }

        if (asset_server_ == nullptr) {
            failed_material_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Cannot load material '{}': asset server is unavailable.", cache_key);
            return defaultMaterialDesc();
        }

        asset::material::MaterialAssetLoader const     loader{*asset_server_};
        asset::material::MaterialAssetLoadResult const load_result = loader.load(cache_key);
        if (!core::ok(load_result)) {
            failed_material_cache_keys_.insert(cache_key);
            DELTA_GRFX_LOG_ERROR("Failed to load material '{}': {}", cache_key, load_result.error().message);
            return defaultMaterialDesc();
        }

        MaterialCacheEntry cache_entry{
            .desc           = materialDescFrom(load_result->asset),
            .reload_tracker = {},
        };
        core::Status const reload_track_status = cache_entry.reload_tracker.track(*asset_server_, cache_key);
        if (!core::ok(reload_track_status)) {
            cache_entry.reload_tracker.reset();
        }
        MaterialDesc const material_desc = cache_entry.desc;
        material_cache_.insert_or_assign(cache_key, std::move(cache_entry));
        return material_desc;
    }

} // namespace delta::grfx::render
