#include "render/server/viewport_debug_resources.hpp"

#include "core/types.hpp"

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] std::string debugResourceName(std::string_view viewport_name, std::string_view attachment) {
            if (viewport_name.empty()) {
                return "viewport.main." + std::string{attachment};
            }

            return "viewport." + std::string{viewport_name} + "." + std::string{attachment};
        }

    } // namespace

    RegisteredViewportDebugResources registerViewportDebugResources(
        FrameDebugRegistry              &registry,
        ViewportDebugResourceDesc const &desc
    ) {
        RegisteredViewportDebugResources result;
        result.color_resource_name = debugResourceName(desc.viewport_name, "color");
        result.depth_resource_name = debugResourceName(desc.viewport_name, "depth");

        result.color_resource_id = registry.registerTextureResource(
            {
                .name   = result.color_resource_name,
                .kind   = DebugInspectableResourceKind::Texture2D,
                .format = desc.color_texture.format,
                .width  = static_cast<core::u32>(desc.target_size.width),
                .height = static_cast<core::u32>(desc.target_size.height),
                .layers = 1,
                .mips   = desc.color_texture.mip_count,
            },
            {
                .texture      = desc.color_texture,
                .texture_cube = {},
            }
        );
        result.depth_resource_id = registry.registerTextureResource(
            {
                .name   = result.depth_resource_name,
                .kind   = DebugInspectableResourceKind::Texture2D,
                .format = desc.depth_texture.format,
                .width  = static_cast<core::u32>(desc.target_size.width),
                .height = static_cast<core::u32>(desc.target_size.height),
                .layers = 1,
                .mips   = desc.depth_texture.mip_count,
            },
            {
                .texture      = desc.depth_texture,
                .texture_cube = {},
            }
        );
        result.viewport_resources = {
            .color = makeViewportColorGraphResource(
                result.color_resource_id,
                result.color_resource_name,
                desc.target_size,
                desc.color_texture.format
            ),
            .depth = makeViewportDepthGraphResource(
                result.depth_resource_id,
                result.depth_resource_name,
                desc.target_size,
                desc.depth_texture.format
            ),
        };
        return result;
    }

} // namespace delta::grfx::render
