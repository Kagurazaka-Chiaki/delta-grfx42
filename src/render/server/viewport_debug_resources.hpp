#ifndef DELTA_GRFX_RENDER_SERVER_VIEWPORT_DEBUG_RESOURCES_HPP
#define DELTA_GRFX_RENDER_SERVER_VIEWPORT_DEBUG_RESOURCES_HPP

#include "platform/window.hpp"
#include "render/debug/frame_debug_registry.hpp"
#include "render/graph/resource.hpp"
#include "rhi/texture.hpp"

#include <string>
#include <string_view>

namespace delta::grfx::render {

    struct ViewportDebugResourceDesc {
        std::string_view   viewport_name;
        FramebufferSize    target_size;
        rhi::Texture2DView color_texture;
        rhi::Texture2DView depth_texture;
    };

    struct RegisteredViewportDebugResources {
        RenderGraphViewportResources viewport_resources;
        DebugResourceId              color_resource_id = 0;
        DebugResourceId              depth_resource_id = 0;
        std::string                  color_resource_name;
        std::string                  depth_resource_name;
    };

    [[nodiscard]] RegisteredViewportDebugResources registerViewportDebugResources(
        FrameDebugRegistry              &registry,
        ViewportDebugResourceDesc const &desc
    );

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_SERVER_VIEWPORT_DEBUG_RESOURCES_HPP
