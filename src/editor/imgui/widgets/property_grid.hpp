#ifndef DELTA_GRFX_EDITOR_IMGUI_WIDGETS_PROPERTY_GRID_HPP
#define DELTA_GRFX_EDITOR_IMGUI_WIDGETS_PROPERTY_GRID_HPP

#include <imgui.h>

#include <string_view>

namespace delta::grfx::editor::imgui {

    struct PropertyGridOptions {
        float label_width_em  = 9.0F;
        float min_label_width = 96.0F;
        float max_label_width = 180.0F;
    };

    // PropertyGrid 是 Inspector 的两列属性布局基础件：
    // 左列承载稳定字段名，右列承载实际值和控件，避免每个 inspector 手写对齐逻辑。
    class PropertyGrid {
      public:
        explicit PropertyGrid(char const *id, PropertyGridOptions options = {}) noexcept;

        [[nodiscard]] bool begin();
        void               end();

        [[nodiscard]] bool beginRow(char const *label);
        void               endRow();
        void               prepareControl() const;

        void textValue(char const *label, std::string_view value);
        void disabledValue(char const *label, std::string_view value);
        void wrappedValue(char const *label, std::string_view value);
        void errorValue(char const *label, std::string_view value);

        [[nodiscard]] bool dragFloat(
            char const *label,
            char const *id,
            float      *value,
            float       speed,
            float       minimum = 0.0F,
            float       maximum = 0.0F,
            char const *format  = "%.3f"
        );
        [[nodiscard]] bool dragFloat3(char const *label, char const *id, float values[3], float speed);
        [[nodiscard]] bool sliderFloat(
            char const *label,
            char const *id,
            float      *value,
            float       minimum,
            float       maximum,
            char const *format
        );
        [[nodiscard]] bool checkbox(char const *label, char const *id, bool *value);
        [[nodiscard]] bool colorEdit4(char const *label, char const *id, float values[4], ImGuiColorEditFlags flags = 0);
        [[nodiscard]] bool button(char const *label, char const *id);
        [[nodiscard]] bool dropButton(char const *label, char const *id);

      private:
        char const         *id_ = nullptr;
        PropertyGridOptions options_{};
        bool                open_ = false;
    };

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_WIDGETS_PROPERTY_GRID_HPP
