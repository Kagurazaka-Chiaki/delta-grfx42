#include "scene/schema.hpp"

#include <doctest/doctest.h>

#include <string_view>
#include <vector>

#include "feature/builtin.hpp"
#include "schema/property.hpp"

namespace delta::grfx::scene {
    namespace {

        [[nodiscard]] schema::PropertySchema const *findProperty(
            ComponentSchema const &component_schema,
            std::string_view       id
        ) noexcept {
            for (schema::PropertySchema const &property: component_schema.contract.properties) {
                if (property.id == id) {
                    return &property;
                }
            }
            return nullptr;
        }

        TEST_CASE("model schema exposes compact model instance properties") {
            std::vector<ComponentSchema> const schemas =
                componentSchemas(feature::builtinFeatureCatalog().sceneComponentRegistry());
            ComponentSchema const *model_schema = nullptr;
            for (ComponentSchema const &component_schema: schemas) {
                if (component_schema.contract.id == "scene.model") {
                    model_schema = &component_schema;
                    break;
                }
            }

            CHECK(model_schema != nullptr);
            if (model_schema == nullptr) {
                return;
            }

            schema::PropertySchema const *enabled = findProperty(*model_schema, "scene.model.enabled");
            schema::PropertySchema const *model   = findProperty(*model_schema, "scene.model.model");
            schema::PropertySchema const *scene   = findProperty(*model_schema, "scene.model.scene");

            CHECK(enabled != nullptr);
            CHECK(model != nullptr);
            CHECK(scene != nullptr);
            if (model == nullptr) {
                return;
            }

            CHECK(model->value_kind == schema::PropertyValueKind::AssetRef);
            CHECK(model->asset_constraint.asset_type == "Model");
        }

    } // namespace
} // namespace delta::grfx::scene
