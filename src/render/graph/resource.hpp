#ifndef DELTA_GRFX_RENDER_GRAPH_RESOURCE_HPP
#define DELTA_GRFX_RENDER_GRAPH_RESOURCE_HPP

#include "core/types.hpp"
#include "platform/window.hpp"
#include "rhi/format.hpp"

#include <string>
#include <utility>

namespace delta::grfx::render {

    using RenderGraphResourceId = core::u64;

    enum class RenderGraphResourceKind {
        Texture2D,
        TextureCube,
        Buffer,
    };

    enum class RenderGraphResourceAccess {
        Read,
        Write,
        ReadWrite,
    };

    struct RenderGraphResource {
        RenderGraphResourceId   id = 0;
        std::string             debug_name;
        RenderGraphResourceKind kind   = RenderGraphResourceKind::Texture2D;
        rhi::TextureFormat      format = rhi::TextureFormat::Unknown;
        core::u32               width  = 0;
        core::u32               height = 0;
        core::u32               layers = 0;
        core::u32               mips   = 0;

        [[nodiscard]] bool isValid() const noexcept {
            return id != 0 && !debug_name.empty() && width > 0 && height > 0 && layers > 0 && mips > 0;
        }
    };

    struct RenderGraphResourceUsage {
        RenderGraphResource       resource;
        RenderGraphResourceAccess access = RenderGraphResourceAccess::Read;
    };

    struct RenderGraphViewportResources {
        RenderGraphResource color;
        RenderGraphResource depth;
    };

    [[nodiscard]] inline RenderGraphResource makeViewportColorGraphResource(
        RenderGraphResourceId id,
        std::string           debug_name,
        FramebufferSize       size,
        rhi::TextureFormat    format
    ) {
        return {
            .id         = id,
            .debug_name = std::move(debug_name),
            .kind       = RenderGraphResourceKind::Texture2D,
            .format     = format,
            .width      = static_cast<core::u32>(size.width),
            .height     = static_cast<core::u32>(size.height),
            .layers     = 1,
            .mips       = 1,
        };
    }

    [[nodiscard]] inline RenderGraphResource makeViewportDepthGraphResource(
        RenderGraphResourceId id,
        std::string           debug_name,
        FramebufferSize       size,
        rhi::TextureFormat    format
    ) {
        return {
            .id         = id,
            .debug_name = std::move(debug_name),
            .kind       = RenderGraphResourceKind::Texture2D,
            .format     = format,
            .width      = static_cast<core::u32>(size.width),
            .height     = static_cast<core::u32>(size.height),
            .layers     = 1,
            .mips       = 1,
        };
    }

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_GRAPH_RESOURCE_HPP
