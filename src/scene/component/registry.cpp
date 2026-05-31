#include "scene/component/registry.hpp"

#include <cassert>
#include <cstddef>
#include <utility>

namespace delta::grfx::scene {
    namespace {

        [[nodiscard]] bool hasSceneComponentEntry(
            World const                       &world,
            EntityId                           entity,
            SceneComponentRegistryEntry const *entry
        ) noexcept {
            return entry != nullptr && hasSceneComponent(world, entity, *entry);
        }

        [[nodiscard]] bool isSceneComponentEntryRemovable(
            World const                       &world,
            EntityId                           entity,
            SceneComponentRegistryEntry const *entry
        ) noexcept {
            return entry != nullptr && isSceneComponentRemovable(world, entity, *entry);
        }

    } // namespace

    SceneComponentRegistry::SceneComponentRegistry(std::vector<SceneComponentDesc> descs) {
        entries_.reserve(descs.size());

        for (std::size_t index = 0; index < descs.size(); ++index) {
            SceneComponentDesc &desc = descs[index];

            for (SceneComponentRegistryEntry const &entry: entries_) {
                assert(entry.schema.contract.id != desc.schema.contract.id);
                assert(entry.schema.contract.type_info.id != desc.schema.contract.type_info.id);
            }

            entries_.push_back(SceneComponentRegistryEntry{
                .schema = std::move(desc.schema),
                .ops    = desc.ops,
                .order  = index,
            });
        }
    }

    std::span<SceneComponentRegistryEntry const> SceneComponentRegistry::entries() const noexcept {
        return entries_;
    }

    SceneComponentRegistryEntry const *SceneComponentRegistry::find(SceneComponentKind kind) const noexcept {
        for (SceneComponentRegistryEntry const &entry: entries_) {
            if (entry.schema.kind == kind) {
                return &entry;
            }
        }
        return nullptr;
    }

    SceneComponentRegistryEntry const *SceneComponentRegistry::findBySchemaId(
        std::string_view component_id
    ) const noexcept {
        for (SceneComponentRegistryEntry const &entry: entries_) {
            if (entry.schema.contract.id == component_id) {
                return &entry;
            }
        }
        return nullptr;
    }

    SceneComponentRegistryEntry const *SceneComponentRegistry::findByTypeId(core::TypeId type_id) const noexcept {
        for (SceneComponentRegistryEntry const &entry: entries_) {
            if (entry.schema.contract.type_info.id == type_id) {
                return &entry;
            }
        }
        return nullptr;
    }

    SceneComponentDraft::SceneComponentDraft(void *draft_object, core::TypeId draft_type_id, DestroyFn destroy_fn) noexcept
        : object(draft_object)
        , type_id(draft_type_id)
        , destroy(destroy_fn) {
    }

    SceneComponentDraft::SceneComponentDraft(SceneComponentDraft &&other) noexcept
        : object(std::exchange(other.object, nullptr))
        , type_id(std::exchange(other.type_id, {}))
        , destroy(std::exchange(other.destroy, nullptr)) {
    }

    SceneComponentDraft &SceneComponentDraft::operator=(SceneComponentDraft &&other) noexcept {
        if (this != &other) {
            reset();
            object  = std::exchange(other.object, nullptr);
            type_id = std::exchange(other.type_id, {});
            destroy = std::exchange(other.destroy, nullptr);
        }
        return *this;
    }

    SceneComponentDraft::~SceneComponentDraft() {
        reset();
    }

    void SceneComponentDraft::reset() noexcept {
        if (object != nullptr && destroy != nullptr) {
            destroy(object);
        }
        object  = nullptr;
        type_id = {};
        destroy = nullptr;
    }

    bool hasSceneComponent(
        World const                       &world,
        EntityId                           entity,
        SceneComponentRegistryEntry const &entry
    ) noexcept {
        return entry.ops.has != nullptr && entry.ops.has(world, entity);
    }

    bool hasSceneComponent(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        SceneComponentKind            kind
    ) noexcept {
        return hasSceneComponentEntry(world, entity, registry.find(kind));
    }

    bool hasSceneComponent(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        std::string_view              component_id
    ) noexcept {
        return hasSceneComponentEntry(world, entity, registry.findBySchemaId(component_id));
    }

    bool isSceneComponentRemovable(
        World const                       &world,
        EntityId                           entity,
        SceneComponentRegistryEntry const &entry
    ) noexcept {
        if (entry.ops.removable == nullptr) {
            return false;
        }
        return entry.ops.removable(world, entity, entry.schema);
    }

    bool isSceneComponentRemovable(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        SceneComponentKind            kind
    ) noexcept {
        return isSceneComponentEntryRemovable(world, entity, registry.find(kind));
    }

    bool isSceneComponentRemovable(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        std::string_view              component_id
    ) noexcept {
        return isSceneComponentEntryRemovable(world, entity, registry.findBySchemaId(component_id));
    }

} // namespace delta::grfx::scene
