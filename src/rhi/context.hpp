#ifndef DELTA_GRFX_RHI_CONTEXT_HPP
#define DELTA_GRFX_RHI_CONTEXT_HPP

#include "core/result.hpp"
#include "rhi/types.hpp"

namespace delta::grfx::rhi {

    using OpenGlProcAddressLoader = void *(*) (char const *name);

    core::Status initialize(OpenGlProcAddressLoader load_proc);
    void         clearDefaultFramebuffer(Extent2D extent, ClearColor color);

} // namespace delta::grfx::rhi

#endif // DELTA_GRFX_RHI_CONTEXT_HPP
