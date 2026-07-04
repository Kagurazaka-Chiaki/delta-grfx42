#include "scene/schema.hpp"

#include "asset/asset_id.hpp"
#include "asset/model/model_asset.hpp"
#include "core/reflection.hpp"
#include "core/types.hpp"
#include "scene/component/registration.hpp"

#include <array>
#include <span>

#include "feature/model/component.hpp"
#include "schema/action.hpp"
#include "schema/component.hpp"
#include "schema/definition/property_builder.hpp"
#include "schema/property.hpp"
#include "schema/property_lens.hpp"
#include "schema/value.hpp"

namespace delta::grfx::feature {
    namespace {

        struct ModelAssetRefLens {
            using Value                     = schema::AssetRefValue;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(
                asset::model::ModelAssetRef const &model
            ) {
                return schema::propertyLensReadOk(Value{model.canonical_uri, model.asset_id.value});
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(
                asset::model::ModelAssetRef &model,
                Value const                 &value
            ) {
                asset::model::ModelAssetRef const before = model;
                model                                    = asset::model::assetModelAssetRef(value.uri, asset::AssetId{value.id});
                return schema::operationOk(before != model);
            }
        };

        struct ModelSceneLens {
            using Value                     = core::i64;
            static constexpr bool kWritable = true;

            [[nodiscard]] static schema::PropertyLensReadResult<Value> read(core::u32 const &scene) {
                return schema::propertyLensReadOk(static_cast<Value>(scene));
            }

            [[nodiscard]] static schema::SchemaOperationOutcome write(core::u32 &scene, Value const &value) {
                if (value < 0) {
                    return schema::operationOk(false);
                }
                core::u32 const before = scene;
                scene                  = static_cast<core::u32>(value);
                return schema::operationOk(before != scene);
            }
        };

        using ModelAssetBinding =
            schema::MemberPropertyLensBinding<scene::ModelComponent, &scene::ModelComponent::model, ModelAssetRefLens>;
        using ModelSceneBinding =
            schema::MemberPropertyLensBinding<scene::ModelComponent, &scene::ModelComponent::scene, ModelSceneLens>;

        constexpr std::array<schema::ActionSchema, 0> kNoActions{};

        constexpr std::array<schema::PropertySchema, 3> kModelProperties{
            schema::reflectedBool(
                "scene.model.enabled",
                "enabled",
                schema::ui("Model", "Enabled", schema::PropertyUiControl::Checkbox, 0)
            ),
            schema::field<ModelAssetBinding>("scene.model.model")
                .ui("Model", "Model Asset", 1)
                .asset(schema::assetConstraint("Model"))
                .build(),
            schema::field<ModelSceneBinding>("scene.model.scene")
                .ui("Model", "Scene", 2)
                .build(),
        };

    } // namespace

    scene::ComponentSchema modelComponentSchema() noexcept {
        return scene::ComponentSchema{
            scene::SceneComponentKind::Extension,
            schema::ComponentSchema{
                                    "scene.model",
                                    "Model",
                                    core::typeInfo<scene::ModelComponent>(),
                                    std::span{kModelProperties},
                                    std::span{kNoActions},
                                    },
            true,
            true,
        };
    }

    void registerModelSceneFeature(scene::SceneComponentRegistryBuilder &registry) {
        registry.add(scene::sceneComponentDesc<scene::ModelComponent>(modelComponentSchema()));
    }

} // namespace delta::grfx::feature
