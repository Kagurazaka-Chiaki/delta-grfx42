#include "scene/query.hpp"

#include "scene/component/registry.hpp"
#include "scene/entity.hpp"
#include "scene/schema.hpp"
#include "scene/world.hpp"

#include <optional>
#include <string>
#include <vector>

namespace delta::grfx::scene {
    namespace {

        [[nodiscard]] std::string entityDisplayName(World const &world, EntityId entity) {
            if (world.hasComponent<delta::grfx::scene::IdentityComponent>(entity) && !world.component<delta::grfx::scene::IdentityComponent>(entity).name.empty()) {
                return world.component<delta::grfx::scene::IdentityComponent>(entity).name;
            }

            return "Entity " + std::to_string(entity.index) + ":" + std::to_string(entity.generation);
        }

        [[nodiscard]] std::optional<ComponentSummary> makeComponentSummary(
            World const                       &world,
            EntityId                           entity,
            SceneComponentRegistryEntry const &entry
        ) {
            return ComponentSummary{
                .kind         = entry.schema.kind,
                .schema_id    = entry.schema.contract.id,
                .type_id      = entry.schema.contract.type_info.id,
                .display_name = entry.schema.contract.label,
                .editable     = entry.schema.editable,
                .removable    = isSceneComponentRemovable(world, entity, entry),
            };
        }

    } // namespace

    std::vector<EntitySummary> queryEntities(World const &world) {
        std::vector<EntitySummary>  summaries;
        std::vector<EntityId> const entities = world.entities();
        summaries.reserve(entities.size());

        for (EntityId const entity: entities) {
            if (std::optional<EntitySummary> const summary = queryEntity(world, entity); summary.has_value()) {
                summaries.push_back(*summary);
            }
        }

        return summaries;
    }

    std::optional<EntitySummary> queryEntity(World const &world, EntityId entity) {
        if (!world.isAlive(entity)) {
            return std::nullopt;
        }

        EntityGuid guid{};
        if (world.hasComponent<delta::grfx::scene::IdentityComponent>(entity)) {
            guid = world.component<delta::grfx::scene::IdentityComponent>(entity).guid;
        }

        return EntitySummary{
            .entity       = entity,
            .guid         = guid,
            .display_name = entityDisplayName(world, entity),
            .alive        = true,
        };
    }

    std::vector<ComponentSummary> queryComponents(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry
    ) {
        std::vector<ComponentSummary> components;
        if (!world.isAlive(entity)) {
            return components;
        }

        for (SceneComponentRegistryEntry const &entry: registry.entries()) {
            if (!hasSceneComponent(world, entity, entry)) {
                continue;
            }

            if (std::optional<ComponentSummary> const summary = makeComponentSummary(world, entity, entry);
                summary.has_value()) {
                components.push_back(*summary);
            }
        }

        return components;
    }

} // namespace delta::grfx::scene
