#include "asset/reload_tracker.hpp"

#include "asset/asset_server.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace delta::grfx::asset {
    namespace {

        [[nodiscard]] std::optional<std::filesystem::file_time_type> readLastWriteTime(
            std::filesystem::path const &path
        ) {
            if (path.empty()) {
                return std::nullopt;
            }

            std::error_code error_code;
            if (!std::filesystem::exists(path, error_code) || error_code) {
                return std::nullopt;
            }

            std::filesystem::file_time_type const value = std::filesystem::last_write_time(path, error_code);
            if (error_code) {
                return std::nullopt;
            }
            return value;
        }

    } // namespace

    void AssetReloadTracker::reset() noexcept {
        state_ = AssetReloadState::Untracked;
        canonical_uri_.clear();
        resolved_path_.clear();
        last_write_time_ = {};
    }

    core::Status AssetReloadTracker::track(AssetServer const &asset_server, std::string canonical_uri) {
        reset();

        AssetParseResult parse_result = asset_server.parseUri(canonical_uri);
        if (!core::ok(parse_result)) {
            return core::fail(parse_result.error());
        }

        canonical_uri_ = std::move(canonical_uri);
        if (asset_server.builtinAssets().owns(*parse_result)) {
            state_ = AssetReloadState::Unresolved;
            return {};
        }

        AssetResolveResult resolve_result = asset_server.resolveUri(canonical_uri_);
        if (!core::ok(resolve_result)) {
            reset();
            return core::fail(resolve_result.error());
        }

        resolved_path_                                                    = std::move(resolve_result->resolved_path);
        std::optional<std::filesystem::file_time_type> const current_time = readLastWriteTime(resolved_path_);
        if (!current_time.has_value()) {
            state_ = AssetReloadState::Missing;
            return {};
        }

        last_write_time_ = *current_time;
        state_           = AssetReloadState::Unchanged;
        return {};
    }

    AssetReloadState AssetReloadTracker::poll() const {
        if (state_ == AssetReloadState::Untracked || state_ == AssetReloadState::Unresolved) {
            return state_;
        }

        std::optional<std::filesystem::file_time_type> const current_time = readLastWriteTime(resolved_path_);
        if (!current_time.has_value()) {
            return AssetReloadState::Missing;
        }
        if (*current_time != last_write_time_) {
            return AssetReloadState::Changed;
        }
        return AssetReloadState::Unchanged;
    }

    void AssetReloadTracker::acceptCurrentTimestamp() {
        if (state_ == AssetReloadState::Untracked || state_ == AssetReloadState::Unresolved) {
            return;
        }

        std::optional<std::filesystem::file_time_type> const current_time = readLastWriteTime(resolved_path_);
        last_write_time_                                                  = current_time.value_or(std::filesystem::file_time_type{});
    }

    std::string_view AssetReloadTracker::canonicalUri() const noexcept {
        return canonical_uri_;
    }

    std::filesystem::path const &AssetReloadTracker::resolvedPath() const noexcept {
        return resolved_path_;
    }

    std::filesystem::file_time_type const &AssetReloadTracker::lastWriteTime() const noexcept {
        return last_write_time_;
    }

} // namespace delta::grfx::asset
