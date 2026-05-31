#ifndef DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_HPP
#define DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_HPP

#include <optional>
#include <span>
#include <string_view>

namespace delta::grfx::editor::imgui {

    enum class EditorPropertyCommitMode {
        Immediate,
        DragCommit,
        DropCommit,
        TextCommit,
        ActionCommit,
        Readonly,
    };

    enum class EditorFloatDisplayMode {
        Raw,
        RadiansAsDegrees,
    };

    struct EditorAssetRefDesc {
        std::string_view accepted_payload_type;
        std::string_view drop_label;
        std::string_view empty_text;
    };

    struct EditorPropertyPresentation {
        std::string_view                  id;
        EditorPropertyCommitMode          commit_mode        = EditorPropertyCommitMode::Readonly;
        EditorFloatDisplayMode            float_display_mode = EditorFloatDisplayMode::Raw;
        float                             drag_speed         = 0.05F;
        float                             minimum            = 0.0F;
        float                             maximum            = 0.0F;
        std::optional<EditorAssetRefDesc> asset_ref;
    };

} // namespace delta::grfx::editor::imgui

namespace delta::grfx::schema {
    struct PropertySchema;
} // namespace delta::grfx::schema

namespace delta::grfx::editor::imgui {

    [[nodiscard]] std::span<EditorPropertyPresentation const> editorPropertyPresentations() noexcept;
    [[nodiscard]] EditorPropertyPresentation const           *editorPropertyPresentation(std::string_view id) noexcept;
    [[nodiscard]] EditorPropertyPresentation                  editorPropertyPresentationFor(
        schema::PropertySchema const &property
    ) noexcept;

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_PROPERTY_SCHEMA_HPP
