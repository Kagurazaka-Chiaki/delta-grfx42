#include "editor/imgui/drag_drop/asset_drag_payload.hpp"
#include "editor/imgui/inspectors/property_schema.hpp"
#include "scene/schema.hpp"

#include <doctest/doctest.h>

#include <optional>
#include <string_view>

#include "feature/builtin.hpp"
#include "schema/property.hpp"

namespace delta::grfx::editor::imgui {
    namespace {

        [[nodiscard]] schema::PropertySchema const *findProperty(
            scene::ComponentSchema const &component_schema,
            std::string_view              id
        ) noexcept {
            for (schema::PropertySchema const &property: component_schema.contract.properties) {
                if (property.id == id) {
                    return &property;
                }
            }
            return nullptr;
        }

        TEST_CASE("model asset presentation accepts GLB model drag payload") {
            std::optional<scene::ComponentSchema> const model =
                scene::componentSchema(feature::builtinFeatureCatalog().sceneComponentRegistry(), "scene.model");
            CHECK(model.has_value());
            if (!model.has_value()) {
                return;
            }

            schema::PropertySchema const *model_asset = findProperty(*model, "scene.model.model");
            CHECK(model_asset != nullptr);
            if (model_asset == nullptr) {
                return;
            }

            EditorPropertyPresentation const presentation = editorPropertyPresentationFor(*model_asset);
            CHECK(presentation.commit_mode == EditorPropertyCommitMode::DropCommit);
            CHECK(presentation.asset_ref.has_value());
            if (!presentation.asset_ref.has_value()) {
                return;
            }

            CHECK(presentation.asset_ref->accepted_payload_type == kAssetModelUriPayloadType);
            CHECK(presentation.asset_ref->drop_label == "Drop GLB Model Here");
            CHECK(presentation.asset_ref->empty_text == "<empty model URI>");
        }

    } // namespace
} // namespace delta::grfx::editor::imgui
