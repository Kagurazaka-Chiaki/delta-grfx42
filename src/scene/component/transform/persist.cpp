#include "scene/component/transform/persist.hpp"

#include "core/result.hpp"
#include "math/lie.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/world.hpp"

#include <memory>
#include <string>
#include <string_view>

#include "io/json.hpp"
#include "io/json/math_json.hpp"
#include "persist/scene/scene_component_codec.hpp"
#include "persist/scene/scene_component_codec_registry.hpp"

namespace delta::grfx::scene {
    namespace {
        class TransformSceneCodec final : public persist::scene::SceneComponentCodec {
          public:
            [[nodiscard]] std::string_view componentId() const noexcept override {
                return "scene.transform";
            }

            [[nodiscard]] bool hasComponent(World const &world, EntityId entity) const override {
                return world.hasComponent<TransformComponent>(entity);
            }

            [[nodiscard]] core::Result<io::json::Value> writeJson(
                World const                       &world,
                EntityId                           entity,
                persist::scene::SceneWriteContext &context
            ) const override {
                (void) context;
                TransformComponent const &transform = world.component<TransformComponent>(entity);

                io::json::Value result    = io::json::Value::object();
                result["translation"]     = io::json::vec3Json(transform.translation);
                result["rotation_vector"] = io::json::vec3Json(transform.rotation.log());
                result["scale"]           = io::json::vec3Json(transform.scale);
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

                TransformComponent       transform;
                io::json::JsonObjectView view{json, std::string{context.path()}};
                core::Status             status = io::json::optionalVec3(view, "translation", transform.translation);
                if (!core::ok(status)) {
                    return status;
                }

                math::Vec3 rotation_vector{};
                status = io::json::optionalVec3(view, "rotation_vector", rotation_vector);
                if (!core::ok(status)) {
                    return status;
                }
                transform.rotation = math::SO3::exp(rotation_vector);

                status = io::json::optionalVec3(view, "scale", transform.scale);
                if (!core::ok(status)) {
                    return status;
                }

                world.setComponent(entity, transform);
                return {};
            }
        };

    } // namespace

    core::Status registerTransformScenePersistCodec(
        persist::scene::SceneComponentCodecRegistry &registry
    ) {
        return registry.add(std::make_unique<TransformSceneCodec>());
    }

} // namespace delta::grfx::scene
