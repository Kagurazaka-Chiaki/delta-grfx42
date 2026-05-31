#ifndef DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_COMPONENT_INSPECTOR_PRESENTATION_HPP
#define DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_COMPONENT_INSPECTOR_PRESENTATION_HPP

#include "scene/component/registry.hpp"
#include "scene/query.hpp"
#include "scene/schema.hpp"

#include <span>

namespace delta::grfx::editor::imgui {

    // EditorComponentPresentationDesc 只表达 Inspector 的展示覆盖策略。
    // 默认展示顺序来自 scene registry，避免新增 component 时必须改 editor 表。
    struct EditorComponentPresentationDesc {
        scene::SceneComponentKind kind         = scene::SceneComponentKind::Identity;
        int                       order        = 0;
        bool                      default_open = true;
    };

    [[nodiscard]] std::span<EditorComponentPresentationDesc const> editorComponentPresentations() noexcept;
    [[nodiscard]] EditorComponentPresentationDesc const           *editorComponentPresentation(
        scene::SceneComponentKind kind
    ) noexcept;
    [[nodiscard]] int editorComponentPresentationOrder(
        scene::SceneComponentRegistry const &registry,
        scene::SceneComponentKind            kind
    ) noexcept;

    void sortEditorComponentSummaries(
        std::span<scene::ComponentSummary>   components,
        scene::SceneComponentRegistry const &registry
    ) noexcept;

} // namespace delta::grfx::editor::imgui

#endif // DELTA_GRFX_EDITOR_IMGUI_INSPECTORS_COMPONENT_INSPECTOR_PRESENTATION_HPP
