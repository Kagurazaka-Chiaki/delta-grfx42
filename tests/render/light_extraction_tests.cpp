#include "math/lie.hpp"
#include "math/scalar.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"
#include "render/item/light_item.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <vector>

#include "feature/directional_light/component.hpp"
#include "feature/directional_light/render_extract.hpp"

namespace delta::grfx::render {
    namespace {

        TEST_CASE("Directional light extraction includes enabled transformed lights") {
            scene::World          world{};
            scene::EntityId const entity = world.createEntity("Sun");
            world.setComponent(entity, scene::TransformComponent{});
            world.setComponent(
                entity,
                scene::DirectionalLightComponent{
                    .enabled   = true,
                    .color     = {1.0F, 0.8F, 0.6F},
                    .intensity = 3.0F,
            }
            );

            std::vector<DirectionalLightItem> const items = extractDirectionalLights(world);

            CHECK(items.size() == 1U);
            if (items.empty()) {
                return;
            }
            CHECK(math::isNearlyEqual(items.front().direction, math::Vec3{0.0F, 0.0F, -1.0F}));
            CHECK(items.front().color == math::Vec3{1.0F, 0.8F, 0.6F});
            CHECK(items.front().intensity == 3.0F);
        }

        TEST_CASE("Directional light extraction skips disabled lights") {
            scene::World          world{};
            scene::EntityId const entity = world.createEntity("DisabledSun");
            world.setComponent(entity, scene::TransformComponent{});
            world.setComponent(entity, scene::DirectionalLightComponent{.enabled = false});

            std::vector<DirectionalLightItem> const items = extractDirectionalLights(world);

            CHECK(items.empty());
        }

        TEST_CASE("Directional light extraction skips lights without transform") {
            scene::World          world{};
            scene::EntityId const entity = world.createEntity("DetachedSun");
            world.setComponent(entity, scene::DirectionalLightComponent{});

            std::vector<DirectionalLightItem> const items = extractDirectionalLights(world);

            CHECK(items.empty());
        }

        TEST_CASE("Directional light extraction transforms local negative z direction") {
            scene::World                    world{};
            scene::EntityId const           entity = world.createEntity("RotatedSun");
            scene::TransformComponent const transform{
                .translation = {5.0F, 6.0F, 7.0F},
                .rotation    = math::SO3::fromAxisAngle({0.0F, 1.0F, 0.0F},
                  math::kHalfPi),
                .scale       = {2.0F, 3.0F, 4.0F},
            };
            world.setComponent(entity, transform);
            world.setComponent(entity, scene::DirectionalLightComponent{});

            std::vector<DirectionalLightItem> const items = extractDirectionalLights(world);

            CHECK(items.size() == 1U);
            if (items.empty()) {
                return;
            }

            math::Vec3 const expected_direction = math::normalized(transform.rotation.rotate({0.0F, 0.0F, -1.0F}));
            CHECK(math::isNearlyEqual(items.front().direction, expected_direction));
        }

    } // namespace
} // namespace delta::grfx::render
