#ifndef DELTA_GRFX_PERSIST_CAPTURE_CAPTURE_CODEC_HPP
#define DELTA_GRFX_PERSIST_CAPTURE_CAPTURE_CODEC_HPP

#include "core/result.hpp"

#include "io/json.hpp"
#include "persist/capture/capture_asset.hpp"

namespace delta::grfx::persist::capture {

    [[nodiscard]] core::Result<CaptureAsset>    captureAssetFromJson(io::json::Value const &value);
    [[nodiscard]] core::Result<io::json::Value> captureAssetToJson(CaptureAsset const &asset);

} // namespace delta::grfx::persist::capture

#endif // DELTA_GRFX_PERSIST_CAPTURE_CAPTURE_CODEC_HPP
