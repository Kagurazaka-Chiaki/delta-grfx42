#ifndef DELTA_GRFX_SCENE_COMPONENT_REGISTRATION_HPP
#define DELTA_GRFX_SCENE_COMPONENT_REGISTRATION_HPP

#include "core/type_id.hpp"
#include "scene/component/desc.hpp"
#include "scene/component/registry.hpp"
#include "scene/entity.hpp"
#include "scene/world.hpp"

#include <utility>
#include <vector>

#include "schema/error.hpp"

namespace delta::grfx::scene {

    struct SceneComponentRegistrationOptions {
        SceneComponentHasFn       has       = nullptr;
        SceneComponentRemovableFn removable = nullptr;
    };

    class SceneComponentRegistryBuilder {
      public:
        void add(SceneComponentDesc desc) {
            entries_.push_back(std::move(desc));
        }

        [[nodiscard]] SceneComponentRegistry build() && {
            return SceneComponentRegistry{std::move(entries_)};
        }

      private:
        std::vector<SceneComponentDesc> entries_;
    };

    [[nodiscard]] inline bool defaultSceneComponentRemovable(
        World const &,
        EntityId,
        ComponentSchema const &schema
    ) noexcept {
        return schema.removable;
    }

    template<typename ComponentT>
    [[nodiscard]] bool hasSceneComponentType(World const &world, EntityId entity) noexcept {
        return world.hasComponent<ComponentT>(entity);
    }

    template<typename ComponentT>
    void destroySceneComponentDraft(void *object) noexcept {
        delete static_cast<ComponentT *>(object);
    }

    template<typename ComponentT>
    [[nodiscard]] SceneComponentDraft createSceneComponentDraft(World const &world, EntityId entity) {
        return SceneComponentDraft{
            new ComponentT{world.component<ComponentT>(entity)},
            core::typeId<ComponentT>(),
            destroySceneComponentDraft<ComponentT>,
        };
    }

    [[nodiscard]] inline schema::AccessStatus missingSceneComponentDraftStatus() {
        return core::fail(schema::AccessErrorCode::ValidationFailed, "Component draft is missing.");
    }

    [[nodiscard]] inline schema::AccessStatus mismatchedSceneComponentDraftStatus() {
        return core::fail(
            schema::AccessErrorCode::ValidationFailed,
            "Component draft type does not match registry entry."
        );
    }

    template<typename ComponentT>
    [[nodiscard]] schema::AccessStatus commitSceneComponentDraft(
        World                     &world,
        EntityId                   entity,
        SceneComponentDraft const &draft
    ) {
        if (draft.object == nullptr) {
            return missingSceneComponentDraftStatus();
        }
        if (draft.type_id != core::typeId<ComponentT>()) {
            return mismatchedSceneComponentDraftStatus();
        }

        world.setComponent(entity, *static_cast<ComponentT const *>(draft.object));
        return core::success<schema::AccessErrorCode>();
    }

    template<typename ComponentT>
    [[nodiscard]] SceneComponentDesc sceneComponentDesc(
        ComponentSchema                   schema,
        SceneComponentRegistrationOptions options = {}
    ) {
        SceneComponentOps const ops{
            .has          = options.has == nullptr ? hasSceneComponentType<ComponentT> : options.has,
            .removable    = options.removable == nullptr ? defaultSceneComponentRemovable : options.removable,
            .create_draft = createSceneComponentDraft<ComponentT>,
            .commit_draft = commitSceneComponentDraft<ComponentT>,
        };

        return SceneComponentDesc{
            .schema = std::move(schema),
            .ops    = ops,
        };
    }

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_COMPONENT_REGISTRATION_HPP
