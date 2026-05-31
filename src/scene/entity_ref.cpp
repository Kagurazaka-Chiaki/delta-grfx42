#include "scene/entity_ref.hpp"

#include "core/result.hpp"
#include "scene/component/identity/component.hpp"
#include "scene/entity_guid_format.hpp"
#include "scene/world.hpp"

#include <string>
#include <string_view>

namespace delta::grfx::scene {
    namespace {

        [[nodiscard]] std::string fallbackEntityLabel(EntityId entity) {
            return "Entity " + std::to_string(entity.index) + ":" + std::to_string(entity.generation);
        }

        [[nodiscard]] bool matchesGuid(World const &world, EntityId entity, EntityGuid guid) {
            return world.hasComponent<IdentityComponent>(entity) &&
                   world.component<IdentityComponent>(entity).guid == guid;
        }

        [[nodiscard]] bool matchesNameOrPath(World const &world, EntityId entity, std::string_view ref) {
            if (!world.hasComponent<IdentityComponent>(entity)) {
                return false;
            }

            IdentityComponent const &identity = world.component<IdentityComponent>(entity);
            return identity.stable_path == ref || identity.name == ref;
        }

    } // namespace

    core::Result<EntityId> resolveEntityRef(World const &world, std::string_view ref) {
        if (ref.empty()) {
            return core::fail(core::ErrorCode::InvalidArgument, "Entity reference is empty.");
        }

        core::Result<EntityGuid> const guid = parseEntityGuidString(ref);
        if (core::ok(guid)) {
            for (EntityId const entity: world.entities()) {
                if (matchesGuid(world, entity, *guid)) {
                    return entity;
                }
            }
            return core::fail(core::ErrorCode::InvalidArgument, "Entity guid not found: " + std::string{ref});
        }

        for (EntityId const entity: world.entities()) {
            if (matchesNameOrPath(world, entity, ref)) {
                return entity;
            }
        }

        return core::fail(core::ErrorCode::InvalidArgument, "Entity reference not found: " + std::string{ref});
    }

    std::string entityRefLabel(World const &world, EntityId entity) {
        if (!world.isAlive(entity)) {
            return fallbackEntityLabel(entity);
        }

        if (!world.hasComponent<IdentityComponent>(entity)) {
            return fallbackEntityLabel(entity);
        }

        IdentityComponent const &identity = world.component<IdentityComponent>(entity);
        std::string              label    = identity.name.empty() ? fallbackEntityLabel(entity) : identity.name;
        if (identity.guid.isValid()) {
            label += " [" + entityGuidString(identity.guid) + "]";
        }
        if (!identity.stable_path.empty()) {
            label += " " + identity.stable_path;
        }
        return label;
    }

} // namespace delta::grfx::scene
