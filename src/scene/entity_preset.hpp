#ifndef DELTA_GRFX_SCENE_ENTITY_PRESET_HPP
#define DELTA_GRFX_SCENE_ENTITY_PRESET_HPP

#include "core/type_id.hpp"
#include "scene/component/desc.hpp"
#include "scene/component/transform/component.hpp"
#include "scene/reflection.hpp"

#include <string>
#include <utility>
#include <vector>

namespace delta::grfx::scene {

    template<typename ComponentT>
    void destroyEntityPresetComponent(void *object) noexcept {
        delete static_cast<ComponentT *>(object);
    }

    template<typename ComponentT>
    [[nodiscard]] SceneComponentDraft makeEntityPresetComponentDraft(ComponentT component) {
        return SceneComponentDraft{
            new ComponentT{std::move(component)},
            core::typeId<ComponentT>(),
            destroyEntityPresetComponent<ComponentT>,
        };
    }

    struct EntityPreset {
        std::string                      name;
        std::vector<SceneComponentDraft> components;

        EntityPreset()                                    = default;
        EntityPreset(EntityPreset const &)                = delete;
        EntityPreset &operator=(EntityPreset const &)     = delete;
        EntityPreset(EntityPreset &&) noexcept            = default;
        EntityPreset &operator=(EntityPreset &&) noexcept = default;

        template<typename ComponentT>
        [[nodiscard]] ComponentT const *component() const noexcept {
            core::TypeId const type_id = core::typeId<ComponentT>();
            for (SceneComponentDraft const &draft: components) {
                if (draft.type_id == type_id) {
                    return static_cast<ComponentT const *>(draft.object);
                }
            }
            return nullptr;
        }

        template<typename ComponentT>
        [[nodiscard]] bool hasComponent() const noexcept {
            return component<ComponentT>() != nullptr;
        }
    };

    class EntityPresetBuilder {
      public:
        explicit EntityPresetBuilder(std::string name) {
            preset_.name = std::move(name);
            with(TransformComponent{});
        }

        EntityPresetBuilder(EntityPresetBuilder const &)                = delete;
        EntityPresetBuilder &operator=(EntityPresetBuilder const &)     = delete;
        EntityPresetBuilder(EntityPresetBuilder &&) noexcept            = default;
        EntityPresetBuilder &operator=(EntityPresetBuilder &&) noexcept = default;

        EntityPresetBuilder &transform(TransformComponent transform) {
            return with(std::move(transform));
        }

        template<typename ComponentT>
        EntityPresetBuilder &with(ComponentT component_value) {
            setComponent(std::move(component_value));
            return *this;
        }

        [[nodiscard]] EntityPreset build() {
            return std::move(preset_);
        }

      private:
        template<typename ComponentT>
        [[nodiscard]] ComponentT *component() noexcept {
            core::TypeId const type_id = core::typeId<ComponentT>();
            for (SceneComponentDraft &draft: preset_.components) {
                if (draft.type_id == type_id) {
                    return static_cast<ComponentT *>(draft.object);
                }
            }
            return nullptr;
        }

        template<typename ComponentT>
        ComponentT &ensureComponent() {
            if (ComponentT *existing = component<ComponentT>(); existing != nullptr) {
                return *existing;
            }

            preset_.components.push_back(makeEntityPresetComponentDraft(ComponentT{}));
            return *static_cast<ComponentT *>(preset_.components.back().object);
        }

        template<typename ComponentT>
        void setComponent(ComponentT component_value) {
            if (ComponentT *existing = component<ComponentT>(); existing != nullptr) {
                *existing = std::move(component_value);
                return;
            }

            preset_.components.push_back(makeEntityPresetComponentDraft(std::move(component_value)));
        }

        EntityPreset preset_;
    };

    [[nodiscard]] inline EntityPresetBuilder entityPreset(std::string name) {
        return EntityPresetBuilder{std::move(name)};
    }

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_ENTITY_PRESET_HPP
