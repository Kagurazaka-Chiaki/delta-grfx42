#include "scene/component/identity/component.hpp"
#include "scene/entity.hpp"
#include "scene/entity_guid_format.hpp"
#include "scene/parent_ref.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <unordered_map>

namespace delta::grfx::scene {
    namespace {

        TEST_CASE("default entity id is invalid") {
            EntityId const entity{};

            CHECK_FALSE(entity.isValid());
            CHECK(entity == EntityId{});
        }

        TEST_CASE("entity id equality uses index and generation") {
            EntityId const first{.index = 1, .generation = 2};
            EntityId const same{.index = 1, .generation = 2};
            EntityId const different_index{.index = 2, .generation = 2};
            EntityId const different_generation{.index = 1, .generation = 3};

            CHECK(first == same);
            CHECK(first != different_index);
            CHECK(first != different_generation);
        }

        TEST_CASE("default entity guid is invalid") {
            EntityGuid const guid{};

            CHECK_FALSE(guid.isValid());
            CHECK(guid == EntityGuid{});
        }

        TEST_CASE("entity guid equality uses high and low words") {
            EntityGuid const first{.high = 1, .low = 2};
            EntityGuid const same{.high = 1, .low = 2};
            EntityGuid const different_high{.high = 3, .low = 2};
            EntityGuid const different_low{.high = 1, .low = 4};

            CHECK(first.isValid());
            CHECK(first == same);
            CHECK(first != different_high);
            CHECK(first != different_low);
        }

        TEST_CASE("entity guid string format round trips") {
            core::Result<EntityGuid> const first = parseEntityGuidString("0:1");
            CHECK(core::ok(first));
            if (!core::ok(first)) {
                return;
            }
            CHECK(*first == EntityGuid{.high = 0, .low = 1});
            CHECK(entityGuidString(*first) == "0:1");

            core::Result<EntityGuid> const second = parseEntityGuidString("12:34");
            CHECK(core::ok(second));
            if (!core::ok(second)) {
                return;
            }
            CHECK(*second == EntityGuid{.high = 12, .low = 34});
            CHECK(entityGuidString(*second) == "12:34");
        }

        TEST_CASE("entity guid string rejects malformed values") {
            CHECK_FALSE(core::ok(parseEntityGuidString("")));
            CHECK_FALSE(core::ok(parseEntityGuidString("1")));
            CHECK_FALSE(core::ok(parseEntityGuidString("a:1")));
            CHECK_FALSE(core::ok(parseEntityGuidString("1:b")));
            CHECK_FALSE(core::ok(parseEntityGuidString("0:0")));
        }

        TEST_CASE("entity guid hash supports unordered map lookup") {
            std::unordered_map<EntityGuid, int, SceneEntityGuidHash> values;
            values[EntityGuid{.high = 12, .low = 34}] = 7;

            CHECK(values.at(EntityGuid{.high = 12, .low = 34}) == 7);
        }

        TEST_CASE("parent ref resolves root and entity references") {
            World          world;
            EntityId const entity = world.createEntity(IdentityComponent{
                .guid        = EntityGuid{.high = 0, .low = 2},
                .name        = "Child",
                .stable_path = "/Child",
            });

            CHECK(isRootParentRef("root"));
            CHECK_FALSE(isRootParentRef("0:2"));

            core::Result<std::optional<EntityId>> const root = resolveParentRef(world, "root");
            CHECK(core::ok(root));
            if (!core::ok(root)) {
                return;
            }
            CHECK_FALSE(root->has_value());

            core::Result<std::optional<EntityId>> const resolved = resolveParentRef(world, "0:2");
            CHECK(core::ok(resolved));
            if (!core::ok(resolved)) {
                return;
            }
            CHECK(resolved->has_value());
            CHECK(**resolved == entity);

            CHECK_FALSE(core::ok(resolveParentRef(world, "missing")));
        }

        TEST_CASE("identity component defaults to empty identity data") {
            IdentityComponent const identity{};

            CHECK_FALSE(identity.guid.isValid());
            CHECK(identity.name.empty());
            CHECK(identity.stable_path.empty());
        }

    } // namespace
} // namespace delta::grfx::scene
