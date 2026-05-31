#ifndef DELTA_GRFX_PERSIST_CAPTURE_IMAGE_WRITER_HPP
#define DELTA_GRFX_PERSIST_CAPTURE_IMAGE_WRITER_HPP

#include "core/result.hpp"
#include "rhi/render_target.hpp"

#include <filesystem>

namespace delta::grfx::persist::capture {

    [[nodiscard]] core::Status writePng(
        std::filesystem::path const     &path,
        rhi::RenderTargetReadback const &readback
    );

} // namespace delta::grfx::persist::capture

#endif // DELTA_GRFX_PERSIST_CAPTURE_IMAGE_WRITER_HPP
