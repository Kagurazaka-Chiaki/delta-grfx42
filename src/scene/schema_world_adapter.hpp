#ifndef DELTA_GRFX_SCENE_SCHEMA_WORLD_ADAPTER_HPP
#define DELTA_GRFX_SCENE_SCHEMA_WORLD_ADAPTER_HPP

#include "scene/component/registry.hpp"
#include "scene/entity.hpp"
#include "scene/schema.hpp"
#include "scene/validation.hpp"

#include <optional>
#include <string_view>

#include "schema/error.hpp"
#include "schema/property.hpp"

namespace delta::grfx::scene {

    class World;

    // schema_world_adapter 是 scene::World 到通用 schema runtime 的适配层。
    // 它不定义 schema contract，也不负责 editor UI；它只负责把实体组件 draft 暴露为
    // schema::PropertyAccessContext，并通过 commit(World&) 写回 scene::World。
    // ScenePropertyAccessContext 持有某个实体组件的 draft 副本。
    // schema 读写只作用在 draft 上；commit(World&) 是唯一持久写回入口，
    // 这样 Inspector 实时预览和 command execute/undo 能共享同一套 scene 写回语义。
    class ScenePropertyAccessContext {
      public:
        [[nodiscard]] static ScenePropertyAccessContext create(
            World const                  &world,
            EntityId                      entity,
            std::string_view              component_id,
            SceneComponentRegistry const &registry
        );

        [[nodiscard]] schema::AccessStatus const   &status() const noexcept;
        [[nodiscard]] bool                          valid() const noexcept;
        [[nodiscard]] schema::PropertyAccessContext propertyContext();
        [[nodiscard]] schema::PropertyAccessContext propertyContext() const;
        [[nodiscard]] schema::AccessStatus          commit(World &world);
        [[nodiscard]] SceneComponentKind            kind() const noexcept;
        [[nodiscard]] std::string_view              componentId() const noexcept;

        template<typename ComponentT>
        [[nodiscard]] ComponentT *component() noexcept {
            return static_cast<ComponentT *>(draft_.object);
        }

        template<typename ComponentT>
        [[nodiscard]] ComponentT const *component() const noexcept {
            return static_cast<ComponentT const *>(draft_.object);
        }

      private:
        ScenePropertyAccessContext() = default;

        EntityId                           entity_;
        SceneComponentRegistry const      *registry_ = nullptr;
        SceneComponentRegistryEntry const *entry_    = nullptr;
        schema::AccessStatus               status_;
        SceneComponentDraft                draft_;
    };

    [[nodiscard]] ValidationStatus validateCanEditSchemaComponent(
        World const                  &world,
        EntityId                      entity,
        std::string_view              component_id,
        SceneComponentRegistry const &registry
    );

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_SCHEMA_WORLD_ADAPTER_HPP
