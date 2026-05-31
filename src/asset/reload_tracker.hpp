#ifndef DELTA_GRFX_ASSET_RELOAD_TRACKER_HPP
#define DELTA_GRFX_ASSET_RELOAD_TRACKER_HPP

#include "core/result.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace delta::grfx::asset {

    class AssetServer;

    enum class AssetReloadState {
        Untracked,
        Unchanged,
        Changed,
        Missing,
        Unresolved,
    };

    // AssetReloadTracker 只跟踪 asset URI 对应文件的时间戳变化，不负责加载、日志或业务降级策略。
    class AssetReloadTracker {
      public:
        void reset() noexcept;

        [[nodiscard]] core::Status     track(AssetServer const &asset_server, std::string canonical_uri);
        [[nodiscard]] AssetReloadState poll() const;
        void                           acceptCurrentTimestamp();

        [[nodiscard]] std::string_view                       canonicalUri() const noexcept;
        [[nodiscard]] std::filesystem::path const           &resolvedPath() const noexcept;
        [[nodiscard]] std::filesystem::file_time_type const &lastWriteTime() const noexcept;

      private:
        AssetReloadState                state_ = AssetReloadState::Untracked;
        std::string                     canonical_uri_;
        std::filesystem::path           resolved_path_;
        std::filesystem::file_time_type last_write_time_{};
    };

} // namespace delta::grfx::asset

#endif // DELTA_GRFX_ASSET_RELOAD_TRACKER_HPP
