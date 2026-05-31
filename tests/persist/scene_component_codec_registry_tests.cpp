#include "core/result.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>
#include <string_view>

#include "feature/builtin.hpp"
#include "persist/scene/scene_component_codec_registry.hpp"

namespace delta::grfx::persist::scene {
    namespace {

        class FakeSceneComponentCodec final : public SceneComponentCodec {
          public:
            explicit FakeSceneComponentCodec(std::string component_id)
                : component_id_(std::move(component_id)) {
            }

            [[nodiscard]] std::string_view componentId() const noexcept override {
                return component_id_;
            }

            [[nodiscard]] bool hasComponent(
                grfx::scene::World const &world,
                grfx::scene::EntityId     entity
            ) const override {
                (void) world;
                (void) entity;
                return false;
            }

            [[nodiscard]] core::Result<io::json::Value> writeJson(
                grfx::scene::World const &world,
                grfx::scene::EntityId     entity,
                SceneWriteContext        &context
            ) const override {
                (void) world;
                (void) entity;
                (void) context;
                return io::json::Value::object();
            }

            [[nodiscard]] core::Status readJsonAndApply(
                grfx::scene::World    &world,
                grfx::scene::EntityId  entity,
                io::json::Value const &json,
                SceneReadContext      &context
            ) const override {
                (void) world;
                (void) entity;
                (void) json;
                (void) context;
                return {};
            }

          private:
            std::string component_id_;
        };

        TEST_CASE("SceneComponentCodecRegistry resolves codecs and preserves order") {
            SceneComponentCodecRegistry registry;

            CHECK(core::ok(registry.add(std::make_unique<FakeSceneComponentCodec>("scene.first"))));
            CHECK(core::ok(registry.add(std::make_unique<FakeSceneComponentCodec>("scene.second"))));

            SceneComponentCodec const *first = registry.find("scene.first");
            CHECK(first != nullptr);
            if (first == nullptr) {
                return;
            }
            CHECK(first->componentId() == "scene.first");
            CHECK(registry.find("scene.missing") == nullptr);

            CHECK(registry.codecs().size() == 2U);
            if (registry.codecs().size() != 2U) {
                return;
            }
            CHECK(registry.codecs()[0]->componentId() == "scene.first");
            CHECK(registry.codecs()[1]->componentId() == "scene.second");
        }

        TEST_CASE("SceneComponentCodecRegistry rejects invalid registrations") {
            SceneComponentCodecRegistry registry;

            CHECK_FALSE(core::ok(registry.add(nullptr)));
            CHECK_FALSE(core::ok(registry.add(std::make_unique<FakeSceneComponentCodec>(""))));

            CHECK(core::ok(registry.add(std::make_unique<FakeSceneComponentCodec>("scene.duplicate"))));
            CHECK_FALSE(core::ok(registry.add(std::make_unique<FakeSceneComponentCodec>("scene.duplicate"))));
        }

        TEST_CASE("SceneReadContext stores entity bindings and pending parents") {
            SceneReadContext context;
            context.setPath("scene.entities[0]");

            grfx::scene::EntityGuid const child_guid{.high = 1, .low = 10};
            grfx::scene::EntityGuid const parent_guid{.high = 1, .low = 11};
            grfx::scene::EntityId const   child{.index = 2, .generation = 1};
            grfx::scene::EntityId const   replacement{.index = 3, .generation = 1};

            context.bindEntity(child_guid, child);
            CHECK(context.entityFromGuid(child_guid).has_value());
            if (!context.entityFromGuid(child_guid).has_value()) {
                return;
            }
            CHECK(*context.entityFromGuid(child_guid) == child);

            context.bindEntity(child_guid, replacement);
            CHECK(context.entityFromGuid(child_guid).has_value());
            if (!context.entityFromGuid(child_guid).has_value()) {
                return;
            }
            CHECK(*context.entityFromGuid(child_guid) == replacement);

            context.addPendingParent(child_guid, parent_guid);
            CHECK(context.path() == "scene.entities[0]");
            CHECK(context.pendingParentLinks().size() == 1U);
            if (context.pendingParentLinks().size() != 1U) {
                return;
            }
            CHECK(context.pendingParentLinks().front().child == child_guid);
            CHECK(context.pendingParentLinks().front().parent == parent_guid);
        }

        TEST_CASE("builtin feature catalog exposes scene component codecs") {
            SceneComponentCodecRegistry const &registry = feature::builtinFeatureCatalog().sceneComponentCodecs();

            CHECK(registry.find("scene.transform") != nullptr);
            CHECK(registry.find("scene.static_mesh") != nullptr);
            CHECK(registry.find("scene.model") != nullptr);
            CHECK(registry.find("scene.camera") != nullptr);
            CHECK(registry.find("scene.directional_light") != nullptr);
            CHECK(registry.find("scene.point_light") != nullptr);
            CHECK(registry.find("scene.skybox") != nullptr);
            CHECK(registry.find("scene.hierarchy") != nullptr);
        }

    } // namespace
} // namespace delta::grfx::persist::scene
