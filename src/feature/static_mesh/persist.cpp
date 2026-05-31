#include "feature/static_mesh/persist.hpp"

#include "core/result.hpp"
#include "scene/world.hpp"

#include <memory>
#include <string>
#include <string_view>

#include "feature/static_mesh/component.hpp"
#include "io/json.hpp"
#include "persist/scene/detail/asset_ref_json.hpp"
#include "persist/scene/scene_component_codec.hpp"
#include "persist/scene/scene_component_codec_registry.hpp"

namespace delta::grfx::scene {
    namespace {
        class StaticMeshSceneCodec final : public persist::scene::SceneComponentCodec {
          public:
            [[nodiscard]] std::string_view componentId() const noexcept override {
                return "scene.static_mesh";
            }

            [[nodiscard]] bool hasComponent(World const &world, EntityId entity) const override {
                return world.hasComponent<StaticMeshComponent>(entity);
            }

            [[nodiscard]] core::Result<io::json::Value> writeJson(
                World const                       &world,
                EntityId                           entity,
                persist::scene::SceneWriteContext &context
            ) const override {
                (void) context;
                StaticMeshComponent const &mesh = world.component<StaticMeshComponent>(entity);

                io::json::Value result = io::json::Value::object();
                result["enabled"]      = mesh.enabled;
                result["mesh"]         = persist::scene::staticMeshRefJson(mesh.mesh);
                result["material"]     = persist::scene::assetUriJson(mesh.material.canonical_uri);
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

                StaticMeshComponent      mesh;
                io::json::JsonObjectView view{json, std::string{context.path()}};
                core::Status             status = view.optionalBool("enabled", mesh.enabled);
                if (!core::ok(status)) {
                    return status;
                }

                if (io::json::Value const *mesh_json = view.optionalField("mesh"); mesh_json != nullptr) {
                    status = persist::scene::readStaticMeshRef(*mesh_json, view.fieldPath("mesh"), mesh.mesh);
                    if (!core::ok(status)) {
                        return status;
                    }
                }
                if (io::json::Value const *material_json = view.optionalField("material"); material_json != nullptr) {
                    status = persist::scene::readMaterialRef(*material_json, view.fieldPath("material"), mesh.material);
                    if (!core::ok(status)) {
                        return status;
                    }
                }

                world.setComponent(entity, std::move(mesh));
                return {};
            }
        };

    } // namespace

    core::Status registerStaticMeshScenePersistCodec(
        persist::scene::SceneComponentCodecRegistry &registry
    ) {
        return registry.add(std::make_unique<StaticMeshSceneCodec>());
    }

} // namespace delta::grfx::scene
