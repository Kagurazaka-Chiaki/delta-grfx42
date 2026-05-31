#ifndef DELTA_GRFX_UI_IMGUI_LAYER_HPP
#define DELTA_GRFX_UI_IMGUI_LAYER_HPP

#include "core/result.hpp"
#include "platform/window.hpp"

#include <string>

namespace delta::grfx {

    [[nodiscard]] inline std::string defaultImGuiFontPath() {
#ifdef DELTA_GRFX_CONTENT_DIR
        return std::string{DELTA_GRFX_CONTENT_DIR} + "/fonts/LXGWWenKaiMono-Regular.ttf";
#else
        return "content/fonts/LXGWWenKaiMono-Regular.ttf";
#endif
    }

    struct ImGuiLayerConfig {
        bool        scale_with_window_dpi = true;
        float       dpi_scale             = 0.0F;
        bool        persist_layout        = false;
        bool        enable_multi_viewport = true;
        std::string font_path             = defaultImGuiFontPath();
        float       font_size             = 14.0F;
    };

    class ImGuiLayer {
      public:
        ImGuiLayer()                              = default;
        ImGuiLayer(ImGuiLayer const &)            = delete;
        ImGuiLayer &operator=(ImGuiLayer const &) = delete;
        ImGuiLayer(ImGuiLayer &&)                 = delete;
        ImGuiLayer &operator=(ImGuiLayer &&)      = delete;
        ~ImGuiLayer();

        core::Status initialize(Window &window, ImGuiLayerConfig config);
        void         shutdown();

        void beginFrame();
        void render();

      private:
        ImGuiLayerConfig config_;
        bool             initialized_ = false;
    };

} // namespace delta::grfx

#endif // DELTA_GRFX_UI_IMGUI_LAYER_HPP
