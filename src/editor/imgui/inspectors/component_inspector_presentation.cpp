#include "editor/imgui/inspectors/component_inspector_presentation.hpp"

#include "scene/component/registry.hpp"

#include <algorithm>
#include <array>
#include <limits>
#include <string_view>

namespace delta::grfx::editor::imgui {
    namespace {

        constexpr std::array<EditorComponentPresentationDesc, 0> kComponentPresentationOverrides{};

        [[nodiscard]] int registryPresentationOrder(
            scene::SceneComponentRegistry const &registry,
            scene::SceneComponentKind            kind
        ) noexcept {
            for (scene::SceneComponentRegistryEntry const &entry: registry.entries()) {
                if (entry.schema.kind == kind) {
                    return static_cast<int>(entry.order * 10U);
                }
            }
            return std::numeric_limits<int>::max();
        }

        [[nodiscard]] int registryPresentationOrderForSchemaId(
            scene::SceneComponentRegistry const &registry,
            std::string_view                     schema_id
        ) noexcept {
            for (scene::SceneComponentRegistryEntry const &entry: registry.entries()) {
                if (entry.schema.contract.id == schema_id) {
                    return static_cast<int>(entry.order * 10U);
                }
            }
            return std::numeric_limits<int>::max();
        }

    } // namespace

    std::span<EditorComponentPresentationDesc const> editorComponentPresentations() noexcept {
        return kComponentPresentationOverrides;
    }

    EditorComponentPresentationDesc const *editorComponentPresentation(scene::SceneComponentKind kind) noexcept {
        for (EditorComponentPresentationDesc const &presentation: kComponentPresentationOverrides) {
            if (presentation.kind == kind) {
                return &presentation;
            }
        }
        return nullptr;
    }

    int editorComponentPresentationOrder(
        scene::SceneComponentRegistry const &registry,
        scene::SceneComponentKind            kind
    ) noexcept {
        if (EditorComponentPresentationDesc const *presentation = editorComponentPresentation(kind);
            presentation != nullptr) {
            return presentation->order;
        }
        return registryPresentationOrder(registry, kind);
    }

    void sortEditorComponentSummaries(
        std::span<scene::ComponentSummary>   components,
        scene::SceneComponentRegistry const &registry
    ) noexcept {
        std::stable_sort(
            components.begin(),
            components.end(),
            [&registry](scene::ComponentSummary const &lhs, scene::ComponentSummary const &rhs) {
                int const lhs_order = lhs.schema_id.empty()
                                        ? editorComponentPresentationOrder(registry, lhs.kind)
                                        : registryPresentationOrderForSchemaId(registry, lhs.schema_id);
                int const rhs_order = rhs.schema_id.empty()
                                        ? editorComponentPresentationOrder(registry, rhs.kind)
                                        : registryPresentationOrderForSchemaId(registry, rhs.schema_id);
                return lhs_order < rhs_order;
            }
        );
    }

} // namespace delta::grfx::editor::imgui
