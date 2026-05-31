#include "feature/camera/persist.hpp"

#include "camera/projection.hpp"
#include "core/result.hpp"
#include "scene/world.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <variant>

#include "feature/camera/component.hpp"
#include "io/json.hpp"
#include "persist/scene/scene_component_codec.hpp"
#include "persist/scene/scene_component_codec_registry.hpp"

namespace delta::grfx::scene {
    namespace {
        [[nodiscard]] core::Status readProjection(
            io::json::Value const    &json,
            std::string_view          context,
            grfx::camera::Projection &out
        ) {
            if (!json.is_object()) {
                return core::fail(core::ErrorCode::ParseError, std::string{context} + " must be an object.");
            }

            io::json::JsonObjectView view{json, std::string{context}};
            std::string              mode   = "perspective";
            core::Status             status = view.optionalString("mode", mode);
            if (!core::ok(status)) {
                return status;
            }

            if (mode == "perspective" || mode == "Perspective") {
                grfx::camera::PerspectiveProjection projection;
                status = view.optionalFloat("fov_y", projection.vertical_fov_y);
                if (!core::ok(status)) {
                    return status;
                }
                status = view.optionalFloat("aspect_ratio", projection.aspect_ratio);
                if (!core::ok(status)) {
                    return status;
                }
                status = view.optionalFloat("near_plane", projection.near_plane);
                if (!core::ok(status)) {
                    return status;
                }
                status = view.optionalFloat("far_plane", projection.far_plane);
                if (!core::ok(status)) {
                    return status;
                }
                out = projection;
                return {};
            }

            if (mode == "orthographic" || mode == "Orthographic") {
                grfx::camera::OrthographicProjection projection;
                status = view.optionalFloat("orthographic_size", projection.vertical_size);
                if (!core::ok(status)) {
                    return status;
                }
                status = view.optionalFloat("aspect_ratio", projection.aspect_ratio);
                if (!core::ok(status)) {
                    return status;
                }
                status = view.optionalFloat("near_plane", projection.near_plane);
                if (!core::ok(status)) {
                    return status;
                }
                status = view.optionalFloat("far_plane", projection.far_plane);
                if (!core::ok(status)) {
                    return status;
                }
                out = projection;
                return {};
            }

            return core::fail(core::ErrorCode::UnsupportedFormat, std::string{context} + ".mode is unsupported.");
        }

        [[nodiscard]] io::json::Value projectionJson(grfx::camera::Projection const &projection) {
            io::json::Value result = io::json::Value::object();
            if (auto const *perspective = std::get_if<grfx::camera::PerspectiveProjection>(&projection);
                perspective != nullptr) {
                result["mode"]         = "perspective";
                result["fov_y"]        = perspective->vertical_fov_y;
                result["aspect_ratio"] = perspective->aspect_ratio;
                result["near_plane"]   = perspective->near_plane;
                result["far_plane"]    = perspective->far_plane;
                return result;
            }

            auto const &orthographic    = std::get<grfx::camera::OrthographicProjection>(projection);
            result["mode"]              = "orthographic";
            result["orthographic_size"] = orthographic.vertical_size;
            result["aspect_ratio"]      = orthographic.aspect_ratio;
            result["near_plane"]        = orthographic.near_plane;
            result["far_plane"]         = orthographic.far_plane;
            return result;
        }

        class CameraSceneCodec final : public persist::scene::SceneComponentCodec {
          public:
            [[nodiscard]] std::string_view componentId() const noexcept override {
                return "scene.camera";
            }

            [[nodiscard]] bool hasComponent(World const &world, EntityId entity) const override {
                return world.hasComponent<CameraComponent>(entity);
            }

            [[nodiscard]] core::Result<io::json::Value> writeJson(
                World const                       &world,
                EntityId                           entity,
                persist::scene::SceneWriteContext &context
            ) const override {
                (void) context;
                CameraComponent const &camera = world.component<CameraComponent>(entity);

                io::json::Value result = io::json::Value::object();
                if (world.hasComponent<MainCameraComponent>(entity)) {
                    result["main"] = true;
                }
                result["projection"] = projectionJson(camera.projection);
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

                CameraComponent          camera;
                bool                     main_camera = false;
                io::json::JsonObjectView view{json, std::string{context.path()}};
                core::Status             status = view.optionalBool("main", main_camera);
                if (!core::ok(status)) {
                    return status;
                }

                if (io::json::Value const *projection = view.optionalField("projection"); projection != nullptr) {
                    status = readProjection(*projection, view.fieldPath("projection"), camera.projection);
                    if (!core::ok(status)) {
                        return status;
                    }
                }

                world.setComponent(entity, camera);
                if (main_camera) {
                    world.setComponent(entity, MainCameraComponent{});
                }
                return {};
            }
        };

    } // namespace

    core::Status registerCameraScenePersistCodec(
        persist::scene::SceneComponentCodecRegistry &registry
    ) {
        return registry.add(std::make_unique<CameraSceneCodec>());
    }

} // namespace delta::grfx::scene
