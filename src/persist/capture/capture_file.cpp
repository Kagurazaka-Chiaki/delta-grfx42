#include "persist/capture/capture_file.hpp"

#include "core/result.hpp"

#include <filesystem>

#include "io/json.hpp"
#include "persist/capture/capture_codec.hpp"

namespace delta::grfx::persist::capture {

    core::Result<CaptureAsset> loadCaptureFile(std::filesystem::path const &path) {
        core::Result<io::json::JsonReader> const reader = io::json::JsonReader::parseObjectFile(path, "Capture");
        if (!core::ok(reader)) {
            return core::fail(reader.error());
        }
        return captureAssetFromJson(reader->value());
    }

    core::Status saveCaptureFile(
        std::filesystem::path const &path,
        CaptureAsset const          &asset,
        CaptureSaveOptions           options
    ) {
        core::Result<io::json::Value> const value = captureAssetToJson(asset);
        if (!core::ok(value)) {
            return core::fail(value.error());
        }

        io::json::JsonWriter writer = io::json::JsonWriter::object();
        writer.value()              = *value;
        return writer.writeFile(path, options.json_indent);
    }

} // namespace delta::grfx::persist::capture
