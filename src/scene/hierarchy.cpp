#include "scene/hierarchy.hpp"

#include "core/result.hpp"
#include "math/matrix.hpp"
#include "scene/component/hierarchy/component.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/component/transform/policy.hpp"
#include "scene/world.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace delta::grfx::scene {
    namespace {

        [[nodiscard]] ValidationStatus hierarchyError(
            ValidationErrorCode code,
            std::string         message
        ) {
            return core::fail(code, std::move(message));
        }

        [[nodiscard]] math::Mat4x4 localMatrix(World const &world, EntityId entity) noexcept {
            if (!world.hasComponent<TransformComponent>(entity)) {
                return math::Mat4x4::identity();
            }
            return world.component<TransformComponent>(entity).localToWorldMatrix();
        }

        [[nodiscard]] std::size_t aliveEntityCount(World const &world) {
            return world.entities().size();
        }

        [[nodiscard]] bool reachesEntity(
            World const &world,
            EntityId     start,
            EntityId     target
        ) {
            EntityId          current   = start;
            std::size_t       guard     = 0;
            std::size_t const max_steps = aliveEntityCount(world);
            while (world.isAlive(current) && guard <= max_steps) {
                if (current == target) {
                    return true;
                }

                std::optional<EntityId> const parent = parentOf(world, current);
                if (!parent.has_value()) {
                    return false;
                }
                current = *parent;
                ++guard;
            }
            return false;
        }

        [[nodiscard]] bool canAttachInSnapshot(
            World const &world,
            EntityId     entity,
            EntityId     parent
        ) {
            return world.isAlive(parent) && parent != entity && !reachesEntity(world, parent, entity);
        }

        void applyParent(World &world, EntityId child, std::optional<EntityId> parent) {
            if (parent.has_value()) {
                world.setComponent(child, HierarchyComponent{.parent = parent});
            } else {
                (void) world.removeComponent<HierarchyComponent>(child);
            }
        }

    } // namespace

    std::size_t EntityIdHash::operator()(EntityId entity) const noexcept {
        return (static_cast<std::size_t>(entity.index) << 32U) ^ static_cast<std::size_t>(entity.generation);
    }

    std::optional<EntityId> parentOf(World const &world, EntityId entity) noexcept {
        if (!world.isAlive(entity) || !world.hasComponent<HierarchyComponent>(entity)) {
            return std::nullopt;
        }
        return world.component<HierarchyComponent>(entity).parent;
    }

    SceneTreeSnapshot buildSceneTreeSnapshot(World const &world) {
        SceneTreeSnapshot           snapshot;
        std::vector<EntityId> const entities = world.entities();
        snapshot.roots.reserve(entities.size());
        snapshot.nodes.reserve(entities.size());

        for (EntityId const entity: entities) {
            std::optional<EntitySummary> const summary = queryEntity(world, entity);
            if (!summary.has_value()) {
                continue;
            }

            snapshot.nodes.emplace(
                entity,
                SceneTreeNodeView{
                    .summary  = *summary,
                    .parent   = parentOf(world, entity),
                    .children = {},
                }
            );
        }

        for (EntityId const entity: entities) {
            auto node_iter = snapshot.nodes.find(entity);
            if (node_iter == snapshot.nodes.end()) {
                continue;
            }

            std::optional<EntityId> const parent = node_iter->second.parent;
            if (parent.has_value() && snapshot.nodes.contains(*parent) &&
                canAttachInSnapshot(world, entity, *parent)) {
                snapshot.nodes[*parent].children.push_back(entity);
            } else {
                snapshot.roots.push_back(entity);
            }
        }

        return snapshot;
    }

    ValidationStatus validateHierarchy(World const &world) {
        for (EntityId const entity: world.entities()) {
            std::optional<EntityId> const parent = parentOf(world, entity);
            if (!parent.has_value()) {
                continue;
            }

            ValidationStatus const status = canSetParent(world, entity, parent);
            if (!core::ok(status)) {
                return status;
            }
        }

        return core::success<ValidationErrorCode>();
    }

    ValidationStatus canSetParent(World const &world, EntityId child, std::optional<EntityId> parent) {
        if (!world.isAlive(child)) {
            return validateEntityAlive(world, child);
        }
        if (!parent.has_value()) {
            return core::success<ValidationErrorCode>();
        }
        if (!world.isAlive(*parent)) {
            return hierarchyError(ValidationErrorCode::HierarchyParentInvalid, "Hierarchy parent is not alive.");
        }
        if (*parent == child) {
            return hierarchyError(ValidationErrorCode::HierarchyCycle, "Entity cannot parent itself.");
        }
        if (reachesEntity(world, *parent, child)) {
            return hierarchyError(
                ValidationErrorCode::HierarchyCycle,
                "Entity cannot be parented to one of its descendants."
            );
        }

        return core::success<ValidationErrorCode>();
    }

    std::optional<math::Mat4x4> localToWorldMatrix(World const &world, EntityId entity) {
        if (!world.isAlive(entity)) {
            return std::nullopt;
        }

        std::vector<EntityId> chain;
        chain.reserve(aliveEntityCount(world));

        EntityId          current   = entity;
        std::size_t       guard     = 0;
        std::size_t const max_steps = aliveEntityCount(world);
        while (world.isAlive(current) && guard <= max_steps) {
            if (std::ranges::find(chain, current) != chain.end()) {
                return std::nullopt;
            }

            chain.push_back(current);
            std::optional<EntityId> const parent = parentOf(world, current);
            if (!parent.has_value()) {
                break;
            }
            if (!world.isAlive(*parent)) {
                return std::nullopt;
            }
            current = *parent;
            ++guard;
        }

        if (guard > max_steps) {
            return std::nullopt;
        }

        math::Mat4x4 result = math::Mat4x4::identity();
        for (auto iter = chain.rbegin(); iter != chain.rend(); ++iter) {
            result = result * localMatrix(world, *iter);
        }
        return result;
    }

    ValidationStatus setParent(
        World                  &world,
        EntityId                child,
        std::optional<EntityId> parent,
        ReparentMode            mode
    ) {
        ValidationStatus const parent_status = canSetParent(world, child, parent);
        if (!core::ok(parent_status)) {
            return parent_status;
        }

        std::optional<TransformComponent> new_transform;
        if (mode == ReparentMode::KeepWorld) {
            std::optional<math::Mat4x4> const old_world = localToWorldMatrix(world, child);
            if (!old_world.has_value()) {
                return hierarchyError(
                    ValidationErrorCode::HierarchyTransformInvalid,
                    "Child world transform could not be resolved."
                );
            }

            math::Mat4x4 new_parent_world = math::Mat4x4::identity();
            if (parent.has_value()) {
                std::optional<math::Mat4x4> const resolved_parent_world = localToWorldMatrix(world, *parent);
                if (!resolved_parent_world.has_value()) {
                    return hierarchyError(
                        ValidationErrorCode::HierarchyTransformInvalid,
                        "Parent world transform could not be resolved."
                    );
                }
                new_parent_world = *resolved_parent_world;
            }

            std::optional<math::Mat4x4> const parent_inverse = math::inverse(new_parent_world);
            if (!parent_inverse.has_value()) {
                return hierarchyError(
                    ValidationErrorCode::HierarchyTransformInvalid,
                    "Parent world transform is not invertible."
                );
            }

            math::Mat4x4 const                            new_local     = *parent_inverse * *old_world;
            std::optional<TransformDecomposeReport> const decomposition = tryDecomposeSceneTransform(new_local);
            if (!decomposition.has_value()) {
                return hierarchyError(
                    ValidationErrorCode::HierarchyTransformInvalid,
                    "Reparented local transform cannot be represented as exact scene TRS."
                );
            }
            new_transform = decomposition->transform;
        }

        if (new_transform.has_value()) {
            world.setComponent(child, *new_transform);
        }
        applyParent(world, child, parent);
        return core::success<ValidationErrorCode>();
    }

} // namespace delta::grfx::scene
