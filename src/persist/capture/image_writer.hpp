#ifndef DELTA_GRFX_PERSIST_CAPTURE_IMAGE_WRITER_HPP
#define DELTA_GRFX_PERSIST_CAPTURE_IMAGE_WRITER_HPP

#include "core/result.hpp"
#include "core/types.hpp"

#include <filesystem>
#include <span>

#include "color/encoding.hpp"

namespace delta::grfx::persist::capture {

    struct Rgba8ImageWriteDesc {
        core::i32                 width    = 0;
        core::i32                 height   = 0;
        color::ColorEncoding      encoding = color::kSrgbEncoding;
        std::span<core::u8 const> pixels_rgba8;
    };

    [[nodiscard]] core::Status writePng(std::filesystem::path const &path, Rgba8ImageWriteDesc const &image);

} // namespace delta::grfx::persist::capture

#endif // DELTA_GRFX_PERSIST_CAPTURE_IMAGE_WRITER_HPP
