#include "feature/skybox/persist.hpp"

#include "core/result.hpp"
#include "scene/world.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include "feature/skybox/component.hpp"
#include "io/json.hpp"
#include "io/json/math_json.hpp"
#include "persist/scene/detail/asset_ref_json.hpp"
#include "persist/scene/scene_component_codec.hpp"
#include "persist/scene/scene_component_codec_registry.hpp"

namespace delta::grfx::scene {
    namespace {

        [[nodiscard]] core::Status readSkyboxFaces(
            io::json::Value const &json,
            std::string_view       context,
            SkyboxFaceSet         &faces
        ) {
            if (!json.is_object()) {
                return core::fail(core::ErrorCode::ParseError, std::string{context} + " must be an object.");
            }

            io::json::JsonObjectView view{json, std::string{context}};
            auto                     read_face = [&](std::string_view name, asset::texture::TextureAssetRef &out) -> core::Status {
                io::json::Value const *face = view.optionalField(name);
                if (face == nullptr) {
                    return {};
                }
                return persist::scene::readTextureRef(*face, view.fieldPath(name), out);
            };

            core::Status status = read_face("right", faces.right);
            if (!core::ok(status)) {
                return status;
            }
            status = read_face("left", faces.left);
            if (!core::ok(status)) {
                return status;
            }
            status = read_face("top", faces.top);
            if (!core::ok(status)) {
                return status;
            }
            status = read_face("bottom", faces.bottom);
            if (!core::ok(status)) {
                return status;
            }
            status = read_face("front", faces.front);
            if (!core::ok(status)) {
                return status;
            }
            return read_face("back", faces.back);
        }

        [[nodiscard]] io::json::Value skyboxFacesJson(SkyboxFaceSet const &faces) {
            io::json::Value result = io::json::Value::object();
            result["right"]        = persist::scene::textureRefJson(faces.right);
            result["left"]         = persist::scene::textureRefJson(faces.left);
            result["top"]          = persist::scene::textureRefJson(faces.top);
            result["bottom"]       = persist::scene::textureRefJson(faces.bottom);
            result["front"]        = persist::scene::textureRefJson(faces.front);
            result["back"]         = persist::scene::textureRefJson(faces.back);
            return result;
        }

        class SkyboxSceneCodec final : public persist::scene::SceneComponentCodec {
          public:
            [[nodiscard]] std::string_view componentId() const noexcept override {
                return "scene.skybox";
            }

            [[nodiscard]] bool hasComponent(World const &world, EntityId entity) const override {
                return world.hasComponent<SkyboxComponent>(entity);
            }

            [[nodiscard]] core::Result<io::json::Value> writeJson(
                World const                       &world,
                EntityId                           entity,
                persist::scene::SceneWriteContext &context
            ) const override {
                (void) context;
                SkyboxComponent const &skybox = world.component<SkyboxComponent>(entity);

                io::json::Value result = io::json::Value::object();
                result["enabled"]      = skybox.enabled;
                result["faces"]        = skyboxFacesJson(skybox.faces);
                if (!skybox.environment_map.canonical_uri.empty()) {
                    result["environment_map"] = persist::scene::textureRefJson(skybox.environment_map);
                }
                result["sky_color"]          = io::json::vec3Json(skybox.sky_color);
                result["ground_color"]       = io::json::vec3Json(skybox.ground_color);
                result["diffuse_intensity"]  = skybox.diffuse_intensity;
                result["specular_intensity"] = skybox.specular_intensity;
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

                SkyboxComponent          skybox;
                io::json::JsonObjectView view{json, std::string{context.path()}};
                core::Status             status = view.optionalBool("enabled", skybox.enabled);
                if (!core::ok(status)) {
                    return status;
                }

                if (io::json::Value const *faces = view.optionalField("faces"); faces != nullptr) {
                    status = readSkyboxFaces(*faces, view.fieldPath("faces"), skybox.faces);
                    if (!core::ok(status)) {
                        return status;
                    }
                }
                if (io::json::Value const *environment_map = view.optionalField("environment_map");
                    environment_map != nullptr) {
                    status = persist::scene::readTextureRef(
                        *environment_map,
                        view.fieldPath("environment_map"),
                        skybox.environment_map
                    );
                    if (!core::ok(status)) {
                        return status;
                    }
                }
                status = io::json::optionalVec3(view, "sky_color", skybox.sky_color);
                if (!core::ok(status)) {
                    return status;
                }
                status = io::json::optionalVec3(view, "ground_color", skybox.ground_color);
                if (!core::ok(status)) {
                    return status;
                }
                status = view.optionalFloat("diffuse_intensity", skybox.diffuse_intensity);
                if (!core::ok(status)) {
                    return status;
                }
                status = view.optionalFloat("specular_intensity", skybox.specular_intensity);
                if (!core::ok(status)) {
                    return status;
                }

                world.setComponent(entity, std::move(skybox));
                return {};
            }
        };

    } // namespace

    core::Status registerSkyboxScenePersistCodec(
        persist::scene::SceneComponentCodecRegistry &registry
    ) {
        return registry.add(std::make_unique<SkyboxSceneCodec>());
    }

} // namespace delta::grfx::scene
