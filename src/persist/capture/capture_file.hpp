#ifndef DELTA_GRFX_PERSIST_CAPTURE_CAPTURE_FILE_HPP
#define DELTA_GRFX_PERSIST_CAPTURE_CAPTURE_FILE_HPP

#include "core/result.hpp"

#include <filesystem>

#include "persist/capture/capture_asset.hpp"

namespace delta::grfx::persist::capture {

    struct CaptureSaveOptions {
        int json_indent = 2;
    };

    [[nodiscard]] core::Result<CaptureAsset> loadCaptureFile(std::filesystem::path const &path);
    [[nodiscard]] core::Status               saveCaptureFile(
        std::filesystem::path const &path,
        CaptureAsset const          &asset,
        CaptureSaveOptions           options = {}
    );

} // namespace delta::grfx::persist::capture

#endif // DELTA_GRFX_PERSIST_CAPTURE_CAPTURE_FILE_HPP
