#ifndef DELTA_GRFX_SCENE_WORLD_HPP
#define DELTA_GRFX_SCENE_WORLD_HPP

#include "core/types.hpp"
#include "math/axis.hpp"
#include "math/vector.hpp"
#include "scene/component/identity/component.hpp"
#include "scene/component/registry.hpp"
#include "scene/component/storage.hpp"
#include "scene/entity.hpp"
#include "scene/entity_preset.hpp"

#include <cassert>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "coordinate/space.hpp"

namespace delta::grfx::scene {

    // World 是场景的结构化语义状态边界，保存实体和组件数据。
    // 它不拥有 GPU 资源、Editor UI、平台窗口或原始输入设备。
    class World {
      public:
        using Space = coordinate::DefaultWorldSpace;

        static constexpr math::AxisDirection3 kUpAxis = Space::kUpAxis;

        World() {
            reset();
        }

        void reset() {
            entity_slots_.clear();
            components_.clear();
            free_entity_indices_.clear();
            next_entity_guid_high_ = 0;
            next_entity_guid_low_  = 1;
        }

        [[nodiscard]] static constexpr math::Vec3 worldUp() noexcept {
            return coordinate::axisDirectionVector(kUpAxis);
        }

        [[nodiscard]] EntityId createEntity(std::string name = {}) {
            return createEntity(
                IdentityComponent{
                    .guid        = {},
                    .name        = std::move(name),
                    .stable_path = {},
                }
            );
        }

        [[nodiscard]] EntityId createEntity(IdentityComponent identity) {
            if (!identity.guid.isValid()) {
                identity.guid = allocateEntityGuid();
            }

            if (!free_entity_indices_.empty()) {
                core::u32 const index = free_entity_indices_.back();
                free_entity_indices_.pop_back();
                entity_slots_[index].alive = true;
                EntityId const entity{.index = index, .generation = entity_slots_[index].generation};
                setComponent(entity, std::move(identity));
                return entity;
            }

            assert(entity_slots_.size() < static_cast<std::size_t>(kInvalidEntityIndex));
            core::u32 const index = static_cast<core::u32>(entity_slots_.size());
            entity_slots_.push_back(EntitySlot{.generation = 1, .alive = true});
            components_.resizeEntities(entity_slots_.size());
            EntityId const entity{.index = index, .generation = 1};
            setComponent(entity, std::move(identity));
            return entity;
        }

        [[nodiscard]] EntityId spawn(SceneComponentRegistry const &registry, EntityPreset preset) {
            EntityId const entity = createEntity(std::move(preset.name));
            for (SceneComponentDraft const &component: preset.components) {
                SceneComponentRegistryEntry const *entry = registry.findByTypeId(component.type_id);
                if (entry == nullptr || entry->ops.commit_draft == nullptr) {
                    continue;
                }

                (void) entry->ops.commit_draft(*this, entity, component);
            }
            return entity;
        }

        [[nodiscard]] EntityId spawn(
            SceneComponentRegistry const &registry,
            EntityPresetBuilder          &builder
        ) {
            return spawn(registry, builder.build());
        }

        [[nodiscard]] EntityId spawn(
            SceneComponentRegistry const &registry,
            EntityPresetBuilder         &&builder
        ) {
            return spawn(registry, builder.build());
        }

        bool destroyEntity(EntityId entity) {
            if (!isAlive(entity)) {
                return false;
            }

            EntitySlot &slot = entity_slots_[entity.index];
            slot.alive       = false;
            ++slot.generation;
            if (slot.generation == 0) {
                slot.generation = 1;
            }

            components_.clearEntity(entity.index);
            free_entity_indices_.push_back(entity.index);
            return true;
        }

        [[nodiscard]] bool isAlive(EntityId entity) const noexcept {
            return entity.isValid() && entity.index < entity_slots_.size() && entity_slots_[entity.index].alive &&
                   entity_slots_[entity.index].generation == entity.generation;
        }

        [[nodiscard]] std::vector<EntityId> entities() const {
            std::vector<EntityId> result;
            result.reserve(entity_slots_.size());
            for (std::size_t index = 0; index < entity_slots_.size(); ++index) {
                EntitySlot const &slot = entity_slots_[index];
                if (slot.alive) {
                    result.push_back(EntityId{
                        .index      = static_cast<core::u32>(index),
                        .generation = slot.generation,
                    });
                }
            }
            return result;
        }

        template<typename ComponentT>
        [[nodiscard]] bool hasComponent(EntityId entity) const noexcept {
            return isAlive(entity) && components_.has<ComponentT>(entity.index);
        }

        template<typename ComponentT>
        [[nodiscard]] ComponentT const &component(EntityId entity) const noexcept {
            assert(hasComponent<ComponentT>(entity));
            return components_.get<ComponentT>(entity.index);
        }

        template<typename ComponentT>
        void setComponent(EntityId entity, ComponentT component) {
            assert(isAlive(entity));
            components_.set(entity.index, std::move(component));
        }

        template<typename ComponentT>
        bool removeComponent(EntityId entity) noexcept {
            if (!isAlive(entity)) {
                return false;
            }
            return components_.remove<ComponentT>(entity.index);
        }

      private:
        struct EntitySlot {
            core::u32 generation = 1;
            bool      alive      = false;
        };

        [[nodiscard]] EntityGuid allocateEntityGuid() noexcept {
            EntityGuid guid{
                .high = next_entity_guid_high_,
                .low  = next_entity_guid_low_,
            };
            ++next_entity_guid_low_;
            if (next_entity_guid_low_ == 0) {
                ++next_entity_guid_high_;
            }
            return guid;
        }

        std::vector<EntitySlot> entity_slots_;
        WorldComponentStorage   components_;
        std::vector<core::u32>  free_entity_indices_;
        core::u64               next_entity_guid_high_ = 0;
        core::u64               next_entity_guid_low_  = 1;
    };

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_WORLD_HPP
