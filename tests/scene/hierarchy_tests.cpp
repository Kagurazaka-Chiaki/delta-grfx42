#include "core/result.hpp"
#include "math/matrix.hpp"
#include "math/scalar.hpp"
#include "scene/component/hierarchy/component.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/hierarchy.hpp"
#include "scene/world.hpp"

#include <doctest/doctest.h>

#include <limits>
#include <optional>

namespace delta::grfx::scene {
    namespace {

        [[nodiscard]] math::Scalar relativeMatrixError(math::Mat4x4 actual, math::Mat4x4 expected) noexcept {
            math::Scalar const denominator =
                math::maximum(math::stableFrobeniusNorm(expected), std::numeric_limits<math::Scalar>::min());
            return math::stableFrobeniusNorm(actual - expected) / denominator;
        }

        [[nodiscard]] TransformComponent transform(
            math::Vec3 translation,
            math::SO3  rotation = math::SO3::identity(),
            math::Vec3 scale    = {1.0F, 1.0F, 1.0F}
        ) noexcept {
            return TransformComponent{
                .translation = translation,
                .rotation    = rotation,
                .scale       = scale,
            };
        }

        TEST_CASE("scene tree snapshot treats missing hierarchy components as roots") {
            World          world;
            EntityId const first  = world.createEntity("First");
            EntityId const second = world.createEntity("Second");

            SceneTreeSnapshot const snapshot = buildSceneTreeSnapshot(world);

            CHECK(snapshot.roots.size() == 2U);
            if (snapshot.roots.size() == 2U) {
                CHECK(snapshot.roots[0] == first);
                CHECK(snapshot.roots[1] == second);
            }
            CHECK(snapshot.nodes.at(first).children.empty());
            CHECK(snapshot.nodes.at(second).children.empty());
        }

        TEST_CASE("scene tree snapshot builds stable parent child order") {
            World          world;
            EntityId const root         = world.createEntity("Root");
            EntityId const first_child  = world.createEntity("FirstChild");
            EntityId const second_child = world.createEntity("SecondChild");
            EntityId const grand_child  = world.createEntity("GrandChild");

            world.setComponent(first_child, HierarchyComponent{.parent = root});
            world.setComponent(second_child, HierarchyComponent{.parent = root});
            world.setComponent(grand_child, HierarchyComponent{.parent = first_child});

            SceneTreeSnapshot const snapshot = buildSceneTreeSnapshot(world);

            CHECK(snapshot.roots.size() == 1U);
            if (snapshot.roots.size() == 1U) {
                CHECK(snapshot.roots.front() == root);
            }
            CHECK(snapshot.nodes.at(root).children.size() == 2U);
            if (snapshot.nodes.at(root).children.size() == 2U) {
                CHECK(snapshot.nodes.at(root).children[0] == first_child);
                CHECK(snapshot.nodes.at(root).children[1] == second_child);
            }
            CHECK(snapshot.nodes.at(first_child).children.size() == 1U);
            if (snapshot.nodes.at(first_child).children.size() == 1U) {
                CHECK(snapshot.nodes.at(first_child).children.front() == grand_child);
            }
        }

        TEST_CASE("hierarchy validation rejects dangling parents self parents and cycles") {
            World          world;
            EntityId const parent = world.createEntity("Parent");
            EntityId const child  = world.createEntity("Child");

            world.setComponent(child, HierarchyComponent{.parent = parent});
            CHECK(core::ok(validateHierarchy(world)));

            (void) world.destroyEntity(parent);
            SceneTreeSnapshot const dangling_snapshot = buildSceneTreeSnapshot(world);
            CHECK(dangling_snapshot.roots.size() == 1U);
            if (dangling_snapshot.roots.size() == 1U) {
                CHECK(dangling_snapshot.roots.front() == child);
            }
            CHECK_FALSE(core::ok(validateHierarchy(world)));

            EntityId const self = world.createEntity("Self");
            CHECK_FALSE(core::ok(canSetParent(world, self, self)));

            EntityId const a = world.createEntity("A");
            EntityId const b = world.createEntity("B");
            world.setComponent(a, HierarchyComponent{.parent = b});
            world.setComponent(b, HierarchyComponent{.parent = a});
            CHECK_FALSE(core::ok(validateHierarchy(world)));
            CHECK_FALSE(core::ok(canSetParent(world, a, b)));
        }

        TEST_CASE("local to world matrix composes parent chain and treats missing transforms as identity") {
            World          world;
            EntityId const root  = world.createEntity("Root");
            EntityId const pivot = world.createEntity("Pivot");
            EntityId const child = world.createEntity("Child");

            TransformComponent const root_transform = transform({1.0F, 2.0F, 3.0F});
            TransformComponent const child_transform =
                transform({0.0F, 4.0F, 0.0F}, math::SO3::fromAxisAngle(math::Vec3{0.0F, 0.0F, 1.0F}, 0.5F));

            world.setComponent(root, root_transform);
            world.setComponent(pivot, HierarchyComponent{.parent = root});
            world.setComponent(child, child_transform);
            world.setComponent(child, HierarchyComponent{.parent = pivot});

            std::optional<math::Mat4x4> const root_world  = localToWorldMatrix(world, root);
            std::optional<math::Mat4x4> const child_world = localToWorldMatrix(world, child);

            CHECK(root_world.has_value());
            CHECK(child_world.has_value());
            if (!root_world.has_value() || !child_world.has_value()) {
                return;
            }

            CHECK(relativeMatrixError(*root_world, root_transform.localToWorldMatrix()) < 1.0e-5F);
            CHECK(
                relativeMatrixError(
                    *child_world,
                    root_transform.localToWorldMatrix() * child_transform.localToWorldMatrix()
                ) < 1.0e-5F
            );
        }

        TEST_CASE("set parent keep local only changes hierarchy") {
            World                    world;
            EntityId const           parent = world.createEntity("Parent");
            EntityId const           child  = world.createEntity("Child");
            TransformComponent const before = transform({1.0F, 2.0F, 3.0F});
            world.setComponent(child, before);

            ValidationStatus const status = setParent(world, child, parent, ReparentMode::KeepLocal);

            CHECK(core::ok(status));
            CHECK(parentOf(world, child) == parent);
            CHECK(world.component<TransformComponent>(child) == before);
        }

        TEST_CASE("set parent keep world preserves child world matrix") {
            World          world;
            EntityId const old_parent = world.createEntity("OldParent");
            EntityId const new_parent = world.createEntity("NewParent");
            EntityId const child      = world.createEntity("Child");

            world.setComponent(old_parent, transform({5.0F, 0.0F, 0.0F}));
            world.setComponent(new_parent, transform({-2.0F, 1.0F, 0.0F}));
            world.setComponent(child, transform({1.0F, 2.0F, 3.0F}));
            world.setComponent(child, HierarchyComponent{.parent = old_parent});

            std::optional<math::Mat4x4> const before_world = localToWorldMatrix(world, child);
            CHECK(before_world.has_value());
            if (!before_world.has_value()) {
                return;
            }

            ValidationStatus const status = setParent(world, child, new_parent, ReparentMode::KeepWorld);

            CHECK(core::ok(status));
            CHECK(parentOf(world, child) == new_parent);
            std::optional<math::Mat4x4> const after_world = localToWorldMatrix(world, child);
            CHECK(after_world.has_value());
            if (after_world.has_value()) {
                CHECK(relativeMatrixError(*after_world, *before_world) < 1.0e-5F);
            }
        }

        TEST_CASE("set parent keep world rejects transforms that cannot be exact scene TRS") {
            World          world;
            EntityId const parent = world.createEntity("Parent");
            EntityId const child  = world.createEntity("Child");

            world.setComponent(
                parent,
                transform(
                    {},
                    math::SO3::fromAxisAngle(math::Vec3{0.0F, 0.0F, 1.0F}, 0.8F),
                    {2.0F, 1.0F, 1.0F}
                )
            );
            world.setComponent(
                child,
                transform({}, math::SO3::fromAxisAngle(math::Vec3{0.0F, 1.0F, 0.0F}, 0.6F))
            );

            std::optional<EntityId> const before_parent    = parentOf(world, child);
            TransformComponent const      before_transform = world.component<TransformComponent>(child);

            ValidationStatus const status = setParent(world, child, parent, ReparentMode::KeepWorld);

            CHECK_FALSE(core::ok(status));
            CHECK(parentOf(world, child) == before_parent);
            CHECK(world.component<TransformComponent>(child) == before_transform);
        }

        TEST_CASE("set parent keep world detaches to root and preserves world matrix") {
            World          world;
            EntityId const parent = world.createEntity("Parent");
            EntityId const child  = world.createEntity("Child");

            world.setComponent(parent, transform({3.0F, 0.0F, 0.0F}));
            world.setComponent(child, transform({1.0F, 0.0F, 0.0F}));
            world.setComponent(child, HierarchyComponent{.parent = parent});

            std::optional<math::Mat4x4> const before_world = localToWorldMatrix(world, child);
            CHECK(before_world.has_value());
            if (!before_world.has_value()) {
                return;
            }

            ValidationStatus const status = setParent(world, child, std::nullopt, ReparentMode::KeepWorld);

            CHECK(core::ok(status));
            CHECK_FALSE(parentOf(world, child).has_value());
            CHECK_FALSE(world.hasComponent<HierarchyComponent>(child));
            std::optional<math::Mat4x4> const after_world = localToWorldMatrix(world, child);
            CHECK(after_world.has_value());
            if (after_world.has_value()) {
                CHECK(relativeMatrixError(*after_world, *before_world) < 1.0e-5F);
            }
        }

    } // namespace
} // namespace delta::grfx::scene
