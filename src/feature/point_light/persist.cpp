#include "feature/point_light/persist.hpp"

#include "core/result.hpp"
#include "scene/world.hpp"

#include <memory>
#include <string>
#include <string_view>

#include "feature/point_light/component.hpp"
#include "io/json.hpp"
#include "io/json/math_json.hpp"
#include "persist/scene/scene_component_codec.hpp"
#include "persist/scene/scene_component_codec_registry.hpp"

namespace delta::grfx::scene {
    namespace {
        class PointLightSceneCodec final : public persist::scene::SceneComponentCodec {
          public:
            [[nodiscard]] std::string_view componentId() const noexcept override {
                return "scene.point_light";
            }

            [[nodiscard]] bool hasComponent(World const &world, EntityId entity) const override {
                return world.hasComponent<PointLightComponent>(entity);
            }

            [[nodiscard]] core::Result<io::json::Value> writeJson(
                World const                       &world,
                EntityId                           entity,
                persist::scene::SceneWriteContext &context
            ) const override {
                (void) context;
                PointLightComponent const &light = world.component<PointLightComponent>(entity);

                io::json::Value result = io::json::Value::object();
                result["enabled"]      = light.enabled;
                result["color"]        = io::json::vec3Json(light.color);
                result["intensity"]    = light.intensity;
                result["range"]        = light.range;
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

                PointLightComponent      light;
                io::json::JsonObjectView view{json, std::string{context.path()}};
                core::Status             status = view.optionalBool("enabled", light.enabled);
                if (!core::ok(status)) {
                    return status;
                }
                status = io::json::optionalVec3(view, "color", light.color);
                if (!core::ok(status)) {
                    return status;
                }
                status = view.optionalFloat("intensity", light.intensity);
                if (!core::ok(status)) {
                    return status;
                }
                status = view.optionalFloat("range", light.range);
                if (!core::ok(status)) {
                    return status;
                }

                world.setComponent(entity, light);
                return {};
            }
        };

    } // namespace

    core::Status registerPointLightScenePersistCodec(
        persist::scene::SceneComponentCodecRegistry &registry
    ) {
        return registry.add(std::make_unique<PointLightSceneCodec>());
    }

} // namespace delta::grfx::scene
