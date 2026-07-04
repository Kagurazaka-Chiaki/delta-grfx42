#ifndef DELTA_GRFX_EDITOR_EDITOR_STATE_HPP
#define DELTA_GRFX_EDITOR_EDITOR_STATE_HPP

#include "editor/editor_command_host.hpp"
#include "editor/editor_layer_config.hpp"
#include "editor/editor_selection.hpp"
#include "render/core/debug_options.hpp"
#include "render/debug/debug_texture_view_request.hpp"

#include <optional>

namespace delta::grfx::editor {

    struct EditorLayoutState {
        bool show_demo_window    = false;
        bool show_metrics_window = false;
        bool show_hierarchy      = true;
        bool show_inspector      = true;
        bool show_viewport       = true;
        bool show_preview        = true;
        bool show_content        = true;
        bool show_console        = true;
        bool show_debug_panel    = true;
        bool show_view_family    = false;
        bool show_status_bar     = false;
    };

    struct EditorRenderDebugSession {
        render::RenderDebugOptions   debug_options{};
        render::RenderOverlayOptions overlay_options{
            .show_world_axes  = false,
            .show_ground_grid = true,
        };
        std::optional<render::DebugTextureViewRequest> texture_view_request;
        bool                                           debug_options_applied   = false;
        bool                                           overlay_options_applied = false;

        void resetApplyState() noexcept;
    };

    // EditorState 保存单次 editor session 的状态，不拥有 world / asset / render 生命周期。
    class EditorState {
      public:
        explicit EditorState(EditorLayerConfig config = {});

        [[nodiscard]] EditorLayoutState              &layout() noexcept;
        [[nodiscard]] EditorLayoutState const        &layout() const noexcept;
        [[nodiscard]] EditorRenderDebugSession       &renderDebug() noexcept;
        [[nodiscard]] EditorRenderDebugSession const &renderDebug() const noexcept;
        [[nodiscard]] EditorSelection                &selection() noexcept;
        [[nodiscard]] EditorSelection const          &selection() const noexcept;
        [[nodiscard]] EditorCommandHost              &commandHost() noexcept;
        [[nodiscard]] EditorCommandHost const        &commandHost() const noexcept;

      private:
        EditorLayoutState        layout_;
        EditorRenderDebugSession render_debug_;
        EditorSelection          selection_;
        EditorCommandHost        command_host_;
    };

} // namespace delta::grfx::editor

#endif // DELTA_GRFX_EDITOR_EDITOR_STATE_HPP
