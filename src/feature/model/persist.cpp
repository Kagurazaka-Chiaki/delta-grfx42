#include "feature/model/persist.hpp"

#include "asset/model/model_asset.hpp"
#include "core/result.hpp"
#include "scene/world.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include "feature/model/component.hpp"
#include "io/json.hpp"
#include "persist/scene/detail/asset_ref_json.hpp"
#include "persist/scene/scene_component_codec.hpp"
#include "persist/scene/scene_component_codec_registry.hpp"

namespace delta::grfx::scene {
    namespace {

        [[nodiscard]] core::Status readModelRef(
            io::json::Value const       &value,
            std::string_view             context,
            asset::model::ModelAssetRef &out
        ) {
            std::string uri;
            if (value.is_string()) {
                uri = value.get<std::string>();
            } else if (value.is_object()) {
                io::json::JsonObjectView view{value, std::string{context}};
                core::Status const       status = view.requiredString("uri", uri);
                if (!core::ok(status)) {
                    return status;
                }
            } else {
                return core::fail(core::ErrorCode::ParseError, std::string{context} + " must be a URI string or object.");
            }

            out = asset::model::assetModelAssetRef(std::move(uri));
            return {};
        }

        class ModelSceneCodec final : public persist::scene::SceneComponentCodec {
          public:
            [[nodiscard]] std::string_view componentId() const noexcept override {
                return "scene.model";
            }

            [[nodiscard]] bool hasComponent(World const &world, EntityId entity) const override {
                return world.hasComponent<ModelComponent>(entity);
            }

            [[nodiscard]] core::Result<io::json::Value> writeJson(
                World const                       &world,
                EntityId                           entity,
                persist::scene::SceneWriteContext &context
            ) const override {
                (void) context;
                ModelComponent const &model = world.component<ModelComponent>(entity);

                io::json::Value result = io::json::Value::object();
                result["enabled"]      = model.enabled;
                result["model"]        = persist::scene::assetUriJson(model.model.canonical_uri);
                result["scene"]        = model.scene;
                return result;
            }

            [[nodiscard]] core::Status readJsonAndApply(
                World                            &world,
                EntityId                          entity,
                io::json::Value const            &json,
                persist::scene::SceneReadContext &context
            ) const override {
                if (!json.is_object()) {
                    return core::fail(core::ErrorCode::ParseError, std::string{context.path()} + " must be an object.");
                }

                ModelComponent           model;
                io::json::JsonObjectView view{json, std::string{context.path()}};
                core::Status             status = view.optionalBool("enabled", model.enabled);
                if (!core::ok(status)) {
                    return status;
                }

                if (io::json::Value const *model_json = view.optionalField("model"); model_json != nullptr) {
                    status = readModelRef(*model_json, view.fieldPath("model"), model.model);
                    if (!core::ok(status)) {
                        return status;
                    }
                }

                if (io::json::Value const *scene_json = view.optionalField("scene"); scene_json != nullptr) {
                    core::u64 scene_index = 0;
                    status                = io::json::readUnsigned(*scene_json, view.fieldPath("scene"), scene_index);
                    if (!core::ok(status)) {
                        return status;
                    }
                    model.scene = static_cast<core::u32>(scene_index);
                }

                world.setComponent(entity, std::move(model));
                return {};
            }
        };

    } // namespace

    core::Status registerModelScenePersistCodec(persist::scene::SceneComponentCodecRegistry &registry) {
        return registry.add(std::make_unique<ModelSceneCodec>());
    }

} // namespace delta::grfx::scene
