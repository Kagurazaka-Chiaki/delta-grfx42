#ifndef DELTA_GRFX_EDITOR_EDITOR_LAYER_CONFIG_HPP
#define DELTA_GRFX_EDITOR_EDITOR_LAYER_CONFIG_HPP

#include "render/core/debug_options.hpp"
#include "render/debug/debug_texture_view_request.hpp"

#include <optional>

namespace delta::grfx {

    struct EditorLayerConfig {
        bool                         show_demo_window    = false;
        bool                         show_metrics_window = false;
        bool                         show_hierarchy      = true;
        bool                         show_inspector      = true;
        bool                         show_viewport       = true;
        bool                         show_preview        = true;
        bool                         show_content        = true;
        bool                         show_console        = true;
        bool                         show_debug_panel    = true;
        bool                         show_view_family    = false;
        bool                         show_status_bar     = false;
        render::RenderDebugOptions   render_debug{};
        render::RenderOverlayOptions render_overlay{
            .show_world_axes  = false,
            .show_ground_grid = true,
        };
        std::optional<render::DebugTextureViewRequest> debug_texture_view_request;
    };

} // namespace delta::grfx

#endif // DELTA_GRFX_EDITOR_EDITOR_LAYER_CONFIG_HPP
