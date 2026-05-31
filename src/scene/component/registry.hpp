#ifndef DELTA_GRFX_SCENE_COMPONENT_REGISTRY_HPP
#define DELTA_GRFX_SCENE_COMPONENT_REGISTRY_HPP

#include "scene/component/desc.hpp"
#include "scene/entity.hpp"

#include <cstddef>
#include <span>
#include <string_view>
#include <vector>

namespace delta::grfx::scene {

    class World;

    // SceneComponentRegistryEntry 是 SceneComponentDesc 固化后的 registry 索引条目。
    // 它可以增加 order 等 registry metadata，但不应成为新的 schema 事实源。
    struct SceneComponentRegistryEntry {
        ComponentSchema   schema;
        SceneComponentOps ops;
        std::size_t       order = 0;

        [[nodiscard]] SceneComponentPropertyFacet propertyFacet() const noexcept {
            return SceneComponentPropertyFacet{
                .properties = schema.contract.properties,
                .actions    = schema.contract.actions,
            };
        }

        [[nodiscard]] std::span<schema::PropertySchema const> properties() const noexcept {
            return schema.contract.properties;
        }

        [[nodiscard]] std::span<schema::ActionSchema const> actions() const noexcept {
            return schema.contract.actions;
        }
    };

    class SceneComponentRegistry {
      public:
        SceneComponentRegistry() = default;
        explicit SceneComponentRegistry(std::vector<SceneComponentDesc> descs);

        [[nodiscard]] std::span<SceneComponentRegistryEntry const> entries() const noexcept;
        [[nodiscard]] SceneComponentRegistryEntry const           *find(SceneComponentKind kind) const noexcept;
        [[nodiscard]] SceneComponentRegistryEntry const           *findBySchemaId(std::string_view component_id) const noexcept;
        [[nodiscard]] SceneComponentRegistryEntry const           *findByTypeId(core::TypeId type_id) const noexcept;

      private:
        std::vector<SceneComponentRegistryEntry> entries_;
    };

    [[nodiscard]] bool hasSceneComponent(
        World const                       &world,
        EntityId                           entity,
        SceneComponentRegistryEntry const &entry
    ) noexcept;
    [[nodiscard]] bool hasSceneComponent(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        SceneComponentKind            kind
    ) noexcept;
    [[nodiscard]] bool hasSceneComponent(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        std::string_view              component_id
    ) noexcept;
    [[nodiscard]] bool isSceneComponentRemovable(
        World const                       &world,
        EntityId                           entity,
        SceneComponentRegistryEntry const &entry
    ) noexcept;
    [[nodiscard]] bool isSceneComponentRemovable(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        SceneComponentKind            kind
    ) noexcept;
    [[nodiscard]] bool isSceneComponentRemovable(
        World const                  &world,
        EntityId                      entity,
        SceneComponentRegistry const &registry,
        std::string_view              component_id
    ) noexcept;

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_COMPONENT_REGISTRY_HPP
