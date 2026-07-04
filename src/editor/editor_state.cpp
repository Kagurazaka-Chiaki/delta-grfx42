#include "editor/editor_state.hpp"

#include <utility>

namespace delta::grfx::editor {

    void EditorRenderDebugSession::resetApplyState() noexcept {
        debug_options_applied   = false;
        overlay_options_applied = false;
    }

    EditorState::EditorState(EditorLayerConfig config)
        : layout_{
              .show_demo_window    = config.show_demo_window,
              .show_metrics_window = config.show_metrics_window,
              .show_hierarchy      = config.show_hierarchy,
              .show_inspector      = config.show_inspector,
              .show_viewport       = config.show_viewport,
              .show_preview        = config.show_preview,
              .show_content        = config.show_content,
              .show_console        = config.show_console,
              .show_debug_panel    = config.show_debug_panel,
              .show_view_family    = config.show_view_family,
              .show_status_bar     = config.show_status_bar,
          }
        , render_debug_{
              .debug_options        = std::move(config.render_debug),
              .overlay_options      = std::move(config.render_overlay),
              .texture_view_request = std::move(config.debug_texture_view_request),
          } {
    }

    EditorLayoutState &EditorState::layout() noexcept {
        return layout_;
    }

    EditorLayoutState const &EditorState::layout() const noexcept {
        return layout_;
    }

    EditorRenderDebugSession &EditorState::renderDebug() noexcept {
        return render_debug_;
    }

    EditorRenderDebugSession const &EditorState::renderDebug() const noexcept {
        return render_debug_;
    }

    EditorSelection &EditorState::selection() noexcept {
        return selection_;
    }

    EditorSelection const &EditorState::selection() const noexcept {
        return selection_;
    }

    EditorCommandHost &EditorState::commandHost() noexcept {
        return command_host_;
    }

    EditorCommandHost const &EditorState::commandHost() const noexcept {
        return command_host_;
    }

} // namespace delta::grfx::editor
